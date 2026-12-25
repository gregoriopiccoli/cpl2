## Context

Il GC e' un mark & sweep che parte dentro un'allocazione, quando gli oggetti nuovi superano una soglia (almeno 5000). In quel momento l'interprete puo' essere a meta' di un built-in o di
una dichiarazione: li' non si puo' eseguire codice cpl2, e durante lo sweep non si puo' allocare. Il vecchio cpl contava i riferimenti ed eseguiva `Done` subito; un errore nel `Done` lo
scriveva e andava avanti.

## Decisions

### Call

- **D1. La chiamata.** `checkMetodiSpeciali` ricorda la posizione di `Call` (`classObj::posCall`): func o proc, non generica. `instanceObj::call` e `callPerNome` mettono il metodo legato
  (`legaMetodo`) al posto dell'istanza sulla pila e lo chiamano. Default, nomi, `@`, variadici, `x!`, stati, invarianti e messaggi sono quindi quelli di `i.Call(...)`. Senza `Call`:
  `class m.C: Call not defined`.
- **D2. Purezza.** In un contesto puro `i()` passa se il `Call` della classe dell'istanza e' puro (`chiamataPura`).
- **D3. Le firme.** Un'istanza sta in un tipo firma se la firma del suo `Call` ci sta, con le regole che valgono per le func. Vale per il **valore** (`-c`, `is`, `switch type`, `catch`), non
  fra tipi: `C` non e' un sottotipo di `(int: int)`, perche' una derivata puo' ridefinire `Call` con un'altra firma. Quindi un `array[C]` marcato non entra in un `array[(int: int)]`.

### Done

- **D4. Forma.** Proc senza parametri, non generica: `class m.C: Done must be a proc with no parameters`. Dentro un `with` della classe e' un errore di compilazione, come `Init`: l'istanza
  verrebbe rilasciata in uno stato qualsiasi.
- **D5. Chi lo deve eseguire.** Ogni istanza di una classe con `Done` entra in una lista a parte alla **fine della costruzione**: se `Init` fallisce, `Done` non gira. Ci entrano
  anche le copie di `Clone()` e le istanze lette da `Retrieve`. La lista non tiene vivi gli oggetti.
- **D6. Il GC non esegue niente.** Dopo la marcatura e prima dello sweep, le istanze della lista non marcate passano in una coda che le tiene vive, e si marca quello che raggiungono: nel
  `Done` gli attributi ci sono ancora. L'oggetto si libera a una raccolta successiva.
- **D7. Quando gira.** All'inizio della riga seguente, cioe' al primo pcode `LINE`. Non serve nessun test nel ciclo: quando la coda non e' vuota si cambia la voce di `LINE` nella tabella
  dei salti `pcodejump`, e la si rimette a posto prima di eseguire. In un corpo tradotto in C++ non ci sono `LINE`: si aspetta il ritorno al codice cpl2.
- **D8. Uno alla volta.** Mentre un `Done` automatico gira non ne parte un altro; quelli scoperti nel frattempo restano in coda. L'ordine non e' garantito, nemmeno fra un oggetto e quelli
  che contiene.
- **D9. Una volta sola.** Un segno nell'istanza, messo **prima** di eseguire il corpo. `o.Done()` a mano mette lo stesso segno; una seconda chiamata non fa niente, come `Close` su un `File`
  chiuso. `inherited()` dentro `Done` esegue sempre il corpo della base: la base non si chiama da sola, come per `Init`. Se `Done` rimette l'oggetto in una variabile, l'oggetto vive ma `Done`
  non si ripete.
- **D10. Errori.** In un `Done` automatico: `m:5: Done of m.C: integer division by zero` su stderr; il programma continua e il codice d'uscita non cambia. In `o.Done()` a mano l'errore arriva a
  chi chiama, come sempre, e `Done` conta come eseguito.
- **D11. Fine del programma.** Prima di liberare i moduli si esegue il `Done` di tutte le istanze rimaste, anche se il programma e' finito con un errore, alla fine della sessione
  interattiva e a ogni giro di `-b`. Un'istanza creata **durante** questa fase non esegue `Done`: altrimenti un `Done` che crea un oggetto della sua classe non finirebbe mai. Un
  programma interrotto con Ctrl-C non esegue niente.
- **D12. Invarianti.** Non si controllano all'uscita di `Done`: l'oggetto non serve piu' e le sue risorse sono state lasciate.
- **D13. Istanze costanti.** `Done` gira, ma se scrive un attributo prende l'errore di sempre (`x: the instance is constant and cannot be modified`). Nel manuale.
- **D14. Clone.** Una copia condivide con l'originale file e altri oggetti che non si copiano, e avra' il suo `Done`. Una classe con `Done` di solito vuole anche un suo `Clone`. Nel
  manuale; nessun controllo.

### verify

- **D15. Call.** Su un ricevente esatto `i(args)` si risolve come `i.Call(args)` (`pre of C.Call`); senza `Call` nella classe esatta e' un errore certo. Altrove resta opaca.
- **D16. Done gira a ogni `LINE`.** Se un modulo letto ha una classe con `Done` (o un modulo importato non si e' potuto leggere), a ogni `LINE` e a ogni chiamata diventano sconosciute le variabili che
  i `Done` possono modificare (`calcolaEffetti` lo sa gia'); se il corpo modifica oggetti diversi da `this`, o chiama codice sconosciuto, anche il contenuto degli oggetti. Un `Done` che scrive solo
  attributi di `this` non toglie niente: nessun altro raggiunge quell'oggetto. Vale anche per le variabili scritte da un ciclo o da un `try`.
- **D17. `o.Done()`** non si risolve: la seconda volta il corpo non gira, e il suo `post` non sarebbe un'ipotesi valida. Il corpo si verifica come ogni metodo.
- **D18. `reads` e `modifies`** di una funzione non comprendono i `Done` automatici che capitano mentre gira: non dipendono da lei. `verify` li conta a parte (D16).

## Risks / Trade-offs

- Un `Done` puo' trovare altri oggetti il cui `Done` e' gia' stato eseguito. Nel manuale: usare solo quello che si possiede.
- Le istanze con `Done` vivono almeno una raccolta in piu'.
- L'inlining di `run()` e' fragile: callgrind su `fib(22)`, ciclo di metodi, creazione di istanze senza `Done`.
- Con `D16` alcuni obblighi oggi dimostrati diventano `not proved`, ma solo nei programmi che hanno un `Done` che tocca altro oltre a `this`.

## Alternatives considered

- **Contare i riferimenti** per avere `Done` immediato: rallenta ogni assegnazione e non libera gli oggetti che si puntano a vicenda.
- **Un test nel ciclo dell'interprete** o a ogni chiamata: costa sempre, anche a chi non usa `Done`.
- **Eseguire `Done` dentro la raccolta**: codice cpl2 a meta' di un built-in o di una dichiarazione.

## Open Questions

Nessuna che blocchi. Fuori: `Call` generico, un comando per forzare la raccolta, un blocco che chiama `Done` da solo all'uscita (oggi `try`/`finally`).
