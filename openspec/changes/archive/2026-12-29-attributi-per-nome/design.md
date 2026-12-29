# Disegno

- **D1. I nomi.** `LoadAttr`/`StoreAttr` e non `Load`/`Store`, che sono nomi naturali per un Dao o un BO. Nessuna classe li ridefinisce, cosi' un modulo
  generico sa sempre che cosa chiama. Deciso dal proprietario del progetto (2026-12-29).
  `AttrType` da' un valore tipo, non una stringa: `Str` ne fa il testo. Di un accessore e' il tipo del risultato di `get_x`, o del parametro di `set_x` se c'e' solo
  quello; di un attributo inoltrato quello che ha nel delegato; un metodo, uno stato, un enum sono un errore. Le regole di D2-D5, D9 e D12 valgono anche per lui; e' puro.
- **D2. Dove si trovano.** In `instanceObj::load`, in `metodoDiIstanza` (era `cloneDiDefault`): tre built-in in `NATIVE_METHODS(instance)`. Ci arriva solo un nome che
  non e' un membro, quindi gli accessi di oggi non pagano niente. Un nome nudo in un metodo non li trova: si scrive `this.LoadAttr(n)`. `v.Dict` non li elenca.
- **D3. Il divieto e' del compilatore.** Un membro di classe `LoadAttr`, `StoreAttr`, `get_LoadAttr`... e' un errore contato, in un punto solo (dove lo
  scope di una classe registra un nome). Un membro ereditato e' gia' stato rifiutato nella sua classe: `ENDCLASS` e `tabellaClasse` di `verify` non cambiano.
- **D4. La stessa strada di `o.x`.** Chiamano `load`/`store` dell'istanza: costanti, istanze congelate, `with`, invarianti, eventi (`ricollega`), accessori
  e deleghe vengono da li'. Va aggiunto quello che oggi sta nei pcode `LOADX`/`STOREX`:
  - `controllaLocale` (un `local` e' un errore anche con `this.LoadAttr`, come `this.x`);
  - la lettura di un `T!` senza valore (`lettoNil`), solo con i tipi controllati, come `armaLetture`.
- **D5. I nomi ammessi.** Quelli definiti dall'oggetto. Un nome con un punto (`campi.init`, `with.1`, `invariant.1`) e' `not found`, e cosi' i metodi comuni
  (`Clone`, `Print`, `LoadAttr`, `StoreAttr`, `AttrType`) se la classe non li dichiara. Il testo si cerca fra i nomi internati **senza aggiungerlo**: un nome mai visto
  dal programma non e' di nessuno, e nomi che arrivano da fuori non devono far crescere la tabella.
- **D6. Il tipo sempre controllato.** I valori arrivano da fuori e `verify` non li vede. L'adattamento e il controllo si fanno prima di scrivere, con
  `tipocheckOpzione` acceso solo per quel tratto (RAII, anche con un'eccezione): senza, un `["a"]` aperto verrebbe marcato `array[int]` prima di guardarlo. Poi si
  scrive il valore gia' adattato. Il predicato di un `with` gira. L'ordine degli errori resta quello di `o.x := v`: nome, `local`, costante, stato, tipo.
  Con un accessore il tipo e' quello del parametro di `set_x`; con una delega si ripete sul delegato, con i suoi tipi. Nel corpo di `set_x` valgono le opzioni del programma.
- **D7. Un solo chiamante di `storeSlot`.** `StoreAttr` passa da `store`, senza scrivere da se': un altro punto di chiamata ha gia' cambiato l'inlining. Da misurare.
- **D8. Purezza.** `LoadAttr` e' pura, come `o.x`. `StoreAttr` no: in un contesto puro e' `StoreAttr is not pure`.
- **D9. `ipc`.** Un altro processo chiama solo i metodi della classe (`posizioneDi` in `eseguiRichiesta`): `LoadAttr` non e' raggiungibile e gli attributi restano
  privati. Va tenuto cosi', con una prova.
- **D10. `verify`, nome costante.** `o.LoadAttr("x")` e `o.StoreAttr("x", v)` seguono il codice di `LOADX`/`STOREX`: stessi obblighi, stessa precisione. In piu', un nome con
  un punto o di un metodo comune non e' un membro.
- **D11. `verify`, nome qualunque**, su un ricevente che e' un'istanza di una classe:
  - `LoadAttr`: un valore qualunque, nessun effetto (come la lettura di `p.x`, deciso il 2026-12-27), obbligo `pre of instance.LoadAttr` `not proved`;
  - `StoreAttr`: obbligo `pre of instance.StoreAttr` `not proved` (nome, tipo, stato, invariante possono fallire). Cambia ogni attributo di ogni oggetto
    (`attrIgnoti`), non le variabili dei moduli, come `p.x := v`. `modifies` che nomina attributi di `this` resta quindi `not proved`; quello delle variabili no.
  - In un metodo l'attributo sconosciuto di `this` e' la voce `this.?`: chi chiama la traduce sul suo ricevente come ogni `this.x`; `modifies this` la copre, una lista di nomi
    e' `not proved` (non `refuted`), e `--effects` scrive `this`.
  - Un ricevente `any` resta una chiamata sconosciuta: puo' essere un `Proxy`.
  - In un `Done` fa dimenticare tutto a ogni riga: lo dice il manuale.
- **D10b. `AttrType` in `verify`.** Nessun effetto; un nome certamente assente o che non e' un attributo e' `refuted`; il risultato e' un `any`.
- **D12. `native auto`.** Un passo dell'interprete.
- **D13. Prove.** Oltre alle fixture, programmi casuali: ogni `o.x`/`o.x := v` riscritto con il nome costante e con il nome in una variabile deve dare la stessa uscita e gli
  stessi errori con `-c`; nessun `assert proved` deve fallire. GC a ogni allocazione. Callgrind su `fib`, ciclo di metodi e ciclo `o.x :=`.

Fuori: creare attributi, un valore di ripiego per un nome che manca, `LoadAttr` su classi e moduli.
