## Context

Una func cpl2 e' un intervallo di p-code: `FUNC`, parametri, `ENDPARM`, corpo, `ENDFUNC`. I `pre` stanno in
testa, i `post` in coda. Il change moduli-descrittivi ha introdotto la parola `native`, corpi-separati il
corpo `... func f`. I tipi si controllano a runtime e, senza `-c`, non si controllano: un `int! n` puo'
ricevere una stringa. Il compilatore non conosce i tipi delle espressioni.

Provato prima di scrivere questa proposta:
- la grammatica con `native ...`: zero conflitti lemon;
- le tre librerie di `esempi/`, caricate da un ospite di prova: esportano un solo simbolo, un
  `cpl2::error` e un `std::bad_alloc` arrivano come errori;
- i tempi, su questa macchina: `fib(32)` 460 ms in cpl2 (762 con `pre` e `post`), 2,6 ms in C++; passare il
  confine costa circa 13 ns con un `int` e 56 con una stringa corta, esclusa la parte dell'interprete, che
  non esiste ancora.

## Goals / Non-Goals

**Goals:**
- scrivere in C++ il corpo di func e proc, a mano, con `int`, `float`, `bool`, `str`;
- distribuire `.pcd` e libreria senza un compilatore C++ sul computer di chi li usa;
- una struttura che la traduzione automatica dei corpi possa riusare com'e'.

**Non-Goals:**
- la traduzione automatica da cpl2 a C++: e' la change seguente;
- array, dict, tuple, date, enum e istanze al confine; parametri `@`, variadici, generici; metodi `native`
  (si scrive un metodo cpl2 che chiama una func `local native`: `esempi/contatore.cpl`);
- chiamare cpl2 dal C++, leggere variabili del modulo dal C++;
- compilare il C++ da `--jit` o dal compilatore: lo fa il programmatore, il `make` o uno script.

## Decisions

### D1. Il corpo native e' p-code: due pcode in un corpo normale

```
FUNC f, parametri, ENDPARM
[PURE]
NATIVE_ARGS                    controllo dei tipi degli argomenti
[old, pre]
NATIVE "<Lfine> f <firma>"     chiama la libreria e salta a Lfine
[corpo cpl2 di riserva]
LABEL Lfine
[post]
ENDFUNC
```

Senza corpo di riserva al posto dell'etichetta c'e' `-`. La firma sta nell'operando, cosi' si confronta con quella
della libreria prima di eseguire il modulo. Default, nomi, `pre`, `post`, `old`, `local`, posizione degli
errori funzionano senza codice nuovo, e il percorso delle chiamate (`procObj::call`) non cambia. `NATIVE`
prende gli argomenti dalle prime posizioni del frame.

Una func `native` chiamata da un'altra func C++ dello stesso file (la ricorsione di `fib`) e' una chiamata
C++: i suoi contratti non si rivalutano. Vale per ogni chiamata che arriva da cpl2.

### D2. Gli argomenti si controllano sempre, prima dei `pre`
Con `-c` spento una stringa in un `int! n` arriverebbe al C++. `NATIVE_ARGS` controlla ogni parametro contro
il suo tipo, come i built-in, con il messaggio di `-c` (`n: value a is not compatible with type int!`). Sta
prima dei `pre`: provando gli esempi, `0 <= n` con una stringa falliva con `int op <= with a non int`. Si
esegue anche quando si usa il corpo di riserva: una func `native` si comporta allo stesso modo con e senza
libreria.

### D3. Il confine e' C, e nessuna memoria cambia proprietario
La libreria esporta un simbolo, `cpl2_native_library`, che da' una tabella: versione, modulo, e per ogni
funzione nome, firma, puntatore. Argomenti e risultato sono `cpl2_value` (un codice e un valore). Il risultato
e l'errore si consegnano con una funzione dell'interprete, che copia subito il testo. Cosi':
- la libreria non dipende dagli oggetti interni e non si rompe quando `strObj` cambia;
- il garbage collector non vede niente;
- interprete e libreria possono usare librerie C++ diverse (su Windows e' la norma).

Scartato l'includere le classi dell'interprete (`strObj`, `lockgc_ptr`): piu' veloce, ma ogni modifica
interna obbligherebbe a ricompilare tutte le librerie.

### D4. I tipi in C++

| cpl2 | parametro | risultato |
|---|---|---|
| `int!` | `int64_t` | `int64_t` |
| `float!` | `double` | `double` |
| `bool!` | `bool` | `bool` |
| `str!` | `const std::string&` | `std::string` |
| `int`, `float`, `bool`, `str` | `std::optional<...>` (per `str`: `const std::optional<std::string>&`) | `std::optional<...>` |
| proc | | `void` |

E' la regola dei built-in. Una `str` si copia all'andata e al ritorno; puo' contenere qualunque byte, e il
testo e' UTF-8: `s.size()` conta i byte, non i caratteri. L'interprete non controlla che una `str` restituita
sia UTF-8 valida, come non lo controlla `file.Read`.

### D5. La firma ammette solo tipi scritti direttamente
Il compilatore non risolve gli alias, quindi `type int! indice` nella firma di una func `native` e' un errore,
come ogni altro tipo: `native 'f': parameter 'a' must be int, float, bool or str`. I tipi con `with` sono
esclusi: per un limite sui valori c'e' il `pre`.

### D6. `--native` genera il raccordo, mai il file dell'utente
`geo_native.h` ha un namespace con il nome del modulo e una dichiarazione per funzione, con la riga del
`.cpl`; `geo_native.cpp` le conversioni e la tabella. Si riscrivono a ogni `--native`. `geo.cpp` non viene mai
creato ne' toccato. Se la firma cambia e il C++ no, l'errore lo da' il compilatore C++ (o il linker, con
`-Wl,-z,defs`). Un nome che in C++ e' una parola riservata (`new`, `delete`) prende un `_` in fondo. Il
`.pcd` e' lo stesso con e senza `--native`, quindi `--jit` continua a funzionare.

Il nome del modulo diventa un namespace: uno che non e' un identificatore C++ (`mio-modulo`) e' un errore solo
con `--native`.

### D7. Si carica prima di eseguire il modulo
Se il p-code contiene `NATIVE`, `caricaModulo` cerca la libreria accanto al `.pcd` (stesso nome, `.so` o, su
Windows, `.dll`), con il percorso assoluto, cosi' il sistema non la cerca altrove. Anche per il programma
principale. Vale questa tabella:

| | tutte con il corpo di riserva | almeno una senza |
|---|---|---|
| la libreria manca | corpi cpl2, in silenzio | errore, il modulo non si carica |
| non si apre, o versione sconosciuta | avviso, corpi cpl2 | errore |
| una firma non corrisponde, o manca | avviso, corpo cpl2 per quella | errore se e' una di quelle senza |

La libreria si apre una volta per processo e non si chiude mai: con `-b`, che ricarica i moduli a ogni giro,
le variabili `static` del C++ restano.

### D8. Errori ed eccezioni
Il raccordo prende ogni eccezione: `cpl2::error` e le `std::exception` diventano un errore cpl2 con il loro
testo, il resto `unknown C++ exception`. L'errore ha il modulo e la riga della dichiarazione, e si prende con
`catch`. Un argomento del tipo sbagliato ha invece la riga della chiamata, come con `-c`. Un accesso sbagliato alla memoria fa cadere l'interprete: non si puo' impedire.

### D9. `pure` e' creduto
Il compilatore non puo' controllare il C++. Una func `pure native` e' una promessa di chi la scrive.

### D10. `verify`
Il C++ di questa change non puo' cambiare niente di cpl2: una chiamata a `NATIVE` non ha effetti sullo stato.
- Senza corpo di riserva il risultato e' un valore qualunque del tipo dichiarato; i `post` risultano `not
  proved` nella funzione, ma chi la chiama puo' usarli, perche' a runtime sono eseguiti sempre.
- Con il corpo di riserva si verifica quello. L'esito parla del corpo cpl2: per il C++ restano i `post`
  eseguiti. Il riassunto "non restituisce mai nil" non si usa per una func `native` con risultato senza `!`:
  il C++ potrebbe restituire `nil`.

### D11. L'interfaccia cresce e basta
Come i `.pcd` vecchi devono girare, cosi' le librerie gia' compilate. `CPL2_NATIVE_VERSION` parte da 1; un
interprete nuovo accetta tutte le versioni precedenti. `native_test.sh` terra' il sorgente di una libreria
della versione 1 da compilare con l'intestazione di allora.

### D12. Il posto della traduzione automatica
La change seguente generera' anche il corpo C++ a partire da quello di riserva. Firma, tabella, caricamento e
controlli restano questi: cambia solo chi scrive `testo::fib`.

## Risks / Trade-offs

- [Chi apre un `.pcd` puo' eseguire codice macchina dalla libreria accanto] -> `--no-native` lo esclude; si
  dice nel manuale. Un programma cpl2 poteva gia' leggere e scrivere file.
- [Le due versioni di una func possono dare risultati diversi] -> `--no-native` permette di confrontarle con
  gli stessi `test`; i `post` si controllano su tutte e due.
- [`int` in C++ trabocca senza errore] -> responsabilita' di chi scrive il corpo; nel manuale. La traduzione
  automatica usera' operazioni controllate.
- [Una libreria per ogni sistema] -> il corpo di riserva fa girare il modulo anche dove manca.
- [`windows.h` in conflitto con i nomi di `interpreter.cpp`] -> non si include: `libreria.cpp` dichiara
  le tre funzioni che usa; da provare su Windows, dove finora non e' stato provato niente.
- [Prestazioni delle chiamate cpl2] -> misurato con callgrind: `fib(24)` 141.718.289 -> 141.719.466 `Ir`, ciclo di
  metodi 248.146.292 -> 248.147.141 (solo avvio). Il codice di caricamento e `posizioneErrore::registra` sono `cold`:
  altrimenti gcc cambiava l'inlining di `run()` e `initParms` (+1/+2%). Una chiamata C++ costa circa 45 ns, una func
  cpl2 minima 27.
- [Funzioni minuscole chiamate milioni di volte] -> il guadagno e' nel lavoro fatto dentro una chiamata, non
  nella chiamata; nel manuale.
