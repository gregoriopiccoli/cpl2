## Context

Una chiamata usa un frame preso da una pila di frame riusati e la stessa pila di valori di chi chiama; `ENDFUNC` ferma il ciclo dell'interprete e il frame torna alla
pila. Un generatore deve fermarsi e ripartire, quindi il suo frame deve sopravvivere alla chiamata. L'iteratore del `for each` (`iterObj::next`) riceve gia'
l'interprete proprio per questo. La grammatica e' stata provata su una copia: nessun conflitto.

## Decisions

- **D1. La chiamata e' quella di sempre.** Lega i parametri, controlla i `pre` e lo stato (`STATE_PRE`); poi il pcode `GENERATOR`, dopo l'ultimo `pre` della testa, sposta
  il contenuto del frame in un frame nuovo, fuori dalla pila, lo da' all'oggetto generatore e termina la chiamata con quell'oggetto come risultato. Cosi' nomi,
  default, variadici, metodi, `inherited` e generici funzionano senza toccare il percorso delle chiamate, che e' il piu' delicato per la velocita'. Un argomento
  sbagliato e' quindi un errore della chiamata, non del primo `Next()`.
- **D2. Riprendere non crea un interprete.** L'oggetto tiene frame, `prg`, `pc` e il pezzo di pila rimasto (iteratori e limiti dei cicli aperti). `riprendi()` rimette il pezzo
  sulla pila di chi consuma, imposta contesto e `pc`, e rientra nel ciclo come fa `pcodeTry`; `YIELD` ferma il ciclo e il pezzo torna nell'oggetto. Scartato un
  `interp` per generatore: la sua pila e' una radice del GC, e un generatore che contiene se stesso non si libererebbe mai.
- **D3. Il frame nuovo** e' un oggetto normale del GC, tracciato dal generatore insieme alla func (che possiede il layout usato dal frame).
- **D4. Il tipo del risultato** lo scrive il compilatore: `GENERATOR_TYPE` prima di `FUNC`, inserito quando legge `generator`. Firme, `-c`, stampa e `verify` vedono una func
  che da' `generator[int]`. `YIELD` adatta e controlla il valore sul tipo dell'elemento: `yield: value x is not compatible with type int`.
- **D5. Metodi**, visibili anche in `g.Dict`:

  | | in corso | finito o chiuso |
  |---|---|---|
  | `Next()` | l'elemento seguente | errore `Next: the generator is finished` |
  | `Eof()` | `true` se non c'e' un altro elemento | `true` |
  | `Close()` | lo finisce, senza eseguire altro | niente |

  `Eof()` deve eseguire il corpo fino al prossimo `yield`; l'elemento trovato resta da parte per `Next()`, e `Close()` lo butta. `Next()` va in errore anche quando scopre solo
  allora che non c'e' altro. Dentro il corpo del generatore stesso, tutti e tre (e un `for each` su di lui) sono `<nome>: the generator is running`.
- **D6. `Eof()` dopo `Close()` e' `true`**, mentre per un `File` chiuso e' un errore: un file si riapre, un generatore no, quindi per lui chiuso e finito sono lo stesso stato.
- **D7. Niente `yield` in `try`, `catch`, `finally`**: girano in un ciclo annidato dell'interprete. Cosi' un generatore abbandonato non ha mai un `finally` in sospeso, e `Close()`
  deve solo lasciare andare il frame. Un `File` aperto nel corpo lo chiude il GC.
- **D8. Che cosa non si combina**, errore di compilazione: `generator` su una proc, parametri `@` (la variabile di chi chiama puo' non esserci piu'), `result`, `post` e
  `>> B`, `native` scritto a mano. Si combina con `local`, `pure`, `reads`, `modifies`, `abstract`, `...`, `pre`, generici, metodi e stati.
- **D9. `pure generator`** vuol dire che il corpo e' puro. `Next`, `Eof` e `Close` invece non sono puri: cambiano il generatore. Una func pura puo' scorrerne uno con `for each`.
- **D10. Un errore nel corpo** arriva a chi ha chiesto l'elemento, con la riga del corpo; il generatore e' finito.
- **D11. Invarianti di classe.** Il corpo di un metodo generatore modifica `this` senza controlli, come ogni metodo; si controllano a ogni sospensione e alla fine, quando il
  controllo torna fuori dall'istanza.
- **D12. Tipo.** `generator[S]` sta in `generator[T]` se `S` sta in `T`: si legge soltanto. L'inferenza dei generici deduce `T` da `generator[T]`.
- **D13. Come valore**: si stampa `<generator m.pari>`; `const` non lo congela; `Clone()` di un contenitore lo condivide; `Save` lo rifiuta come una funzione.
- **D14. `for each`**: niente chiave (`k: generators have no key`), come tuple ed enum. Un generatore con un nome riprende da dov'era e a fine ciclo non si chiude da solo.
- **D15. `native auto`**: il corpo di un generatore non si traduce. Scritto sulla func e' un errore; con `module` o `class native auto` la func resta interpretata. Chi consuma un
  generatore si traduce.
- **D16. `verify`.**
  - Un `for each` su un valore che potrebbe essere un generatore ha gli effetti di una chiamata sconosciuta a ogni giro. **Oggi si presume che non esegua codice**: su un `any` un
    `assert` dopo il ciclo e' `proved`. Array, dict, tuple ed enum noti restano come ora.
  - Nel corpo del generatore, dopo `yield` tutte le variabili del modulo e il contenuto degli oggetti sono sconosciuti: nel frattempo ha girato chi consuma. Parametri e
    variabili locali restano note.
  - La chiamata da' i `pre of f` e un valore `generator[T]` non `nil`; `yield` da' l'obbligo `type of yield`.
  - `reads`/`modifies` di un generatore riguardano il suo corpo; chi lo consuma ha effetti `not known`, tranne in un `for each` direttamente su una chiamata nota.
  - **Il tipo `with` della variabile di un `for each`** diventa un'ipotesi a ogni giro, su ogni collezione: con `-c` l'interprete lo ha controllato assegnandola. Con
    `type int! with ... pari`, `func pari f() generator` promette (`type of yield`) e `for each pari v in f()` usa.
  - **`Next()`** ha l'obbligo `pre of generator.Next`: dimostrato dopo `not g.Eof()` se nel frattempo non e' girato altro codice, confutato dopo `g.Close()`. Un
    generatore il cui corpo non arriva mai alla fine non finisce: `Eof()` e' `false` finche' nessuno puo' averlo chiuso.
- **D17. Domande e `elaborate`**: l'impronta comprende i pcode nuovi; `var ? g := pari()` diventa `var generator[int] g`.

## Risks / Trade-offs

- Il pcode `GENERATOR` sposta un frame: `LOAD_LOCAL` e i nomi di modulo per posizione valgono solo se il frame nuovo ha lo stesso layout. Va provato con metodi, generici e
  moduli diversi.
- Generatori annidati a lungo (`g := aggiungi(g)` in un ciclo) usano la pila del C++ a ogni elemento, come una ricorsione.
- Alcuni `proved` su `for each` di un `any` diventeranno `not proved`.
- Velocita': le func normali non eseguono niente in piu'; va misurato con callgrind, perche' l'inlining di `run()` e' fragile.

## Open Questions

Nessuna che blocchi. Rimandati: `Next(fallback)`, `yield` nei `try`, un `yield` che consegna tutti gli elementi di un altro generatore, le catene parallele.
