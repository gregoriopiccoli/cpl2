# Design

## Context

Array, dict, tuple e istanze sono oggetti condivisi: un'assegnazione o un argomento copiano il
riferimento. Il `const` profondo (change const-profondo) congela un valore con tutto cio' che contiene
(`congela()`, bit `congelato` di `arrayObj`/`dictObj`/`tupleObj`, layout privato tutto costante per
un'istanza) e oggi non c'e' modo di tornare a una versione modificabile. I metodi built-in dei tipi
stanno in `NATIVE_METHODS(<tipo>)`; i metodi speciali delle classi (`Init`, `Slice`, `Storeslice`,
`Eq`) hanno una posizione in `classObj` calcolata a `ENDCLASS` da `checkMetodiSpeciali()` e, quando
servono implicitamente, si chiamano sullo stack di `interpCorrente` (`legaMetodo`, come
`instanceObj::slice`/`eq`). Decisioni del proprietario (2026-12-19): copia profonda; senza `Clone`
una copia di default; la copia di una costante non e' congelata; `Clone` anche sulle tuple.

## Goals / Non-Goals

**Goals:**
- `a.Clone()`, `d.Clone()`, `t.Clone()`, `o.Clone()`: una copia profonda, indipendente dall'originale.
- Un metodo speciale `Clone` per le classi che hanno bisogno di una copia diversa da quella degli
  attributi, usato anche dalla copia profonda dei contenitori.
- Condivisioni e cicli conservati; la copia di un valore congelato e' modificabile.
- Nessun costo per chi non clona: `fib(22)` e il ciclo di metodi invariati.

**Non-Goals:**
- Una copia superficiale (`Clone(deep := false)`): si puo' aggiungere dopo se serve.
- `Freeze()` (congelare senza dichiarare una costante): resta in todo.
- Clonare funzioni, classi, moduli, `File`: restano condivisi.
- Modellare `Clone` in `verify` oltre a una chiamata opaca.

## Decisions

### D1. Una funzione di copia profonda con la mappa dei gia' copiati
`obj* cloneProfondo(obj* v, mappa& copiati, interp& in)`: se `v` e' gia' in `copiati` restituisce la
sua copia (condivisioni e cicli); altrimenti per genere:
- `arrayObj`/`dictObj`/`tupleObj`: crea il contenitore nuovo con lo stesso `marchio`, **lo registra
  in `copiati` prima di copiare gli elementi** (cosi' un ciclo si chiude), poi copia ogni elemento
  con `cloneProfondo` e lo scrive senza passare da `scriviElemento` (il tipo e' gia' quello giusto:
  stesso marchio). `congelato` resta `false`.
- `instanceObj`: se la classe ha `Clone` (`posClone >= 0`) lo chiama (D3) e registra il risultato;
  altrimenti la copia di default (D2).
- ogni altro valore: se stesso (immutabile o non copiabile).
La mappa (`copiaProfonda::fatte`) e' locale a una chiamata di `Clone`; le copie in costruzione devono
restare visibili al GC. Scelta in implementazione: ogni copia registrata si blocca con un `lockgc_ptr`
(`copiaProfonda::bloccate`) fino alla fine della clonazione, anche se un errore la interrompe; il GC
non si sospende, perche' un `Clone` scritto in una classe esegue codice qualunque, che puo' allocare
molto. Provato con valgrind su cloni di migliaia di elementi con raccolte durante la copia.

### D2. La copia di default di un'istanza
Una nuova `instanceObj` della stessa classe (layout della classe, non quello privato di un'istanza
congelata: la copia non e' congelata), registrata in `copiati`, poi per ogni slot **materializzato**
dell'originale che non e' un metodo legato (`methObj`/`methFuncObj`/`templateLegato`, legati
all'originale) il valore `cloneProfondo` nella stessa posizione; gli slot non materializzati restano
`theUninit` e si materializzano dalla classe come sempre. Non si eseguono `Init` ne' gli
inizializzatori: la copia ha lo stato dell'originale. Alla fine, se la classe ha invarianti,
`invariantiValgono(copia, in, "Clone")`, come dopo una costruzione (un'istanza clonata da dentro un
metodo, a meta' di un'operazione, puo' essere non valida).

### D3. Il metodo speciale `Clone`
`checkMetodiSpeciali()` aggiunge `posClone=controlla(iClone, 2, 0, "Clone must be a func with no
parameters")`: la lambda esistente controlla genericita' (`Clone cannot be generic`), genere e numero
di parametri, membri ereditati compresi. `o.Clone()` scritto nel sorgente e' una chiamata normale al
metodo (nessun controllo in piu': e' il metodo della classe). Dentro una copia profonda (D1) il metodo
si chiama come `instanceObj::eq` (legato all'istanza, sullo stack di `interpCorrente`, `call(0, in)`)
e il risultato deve essere un'istanza la cui classe `derivaDa` quella dell'originale, altrimenti
`Clone: the result is not an instance of m.C` (cold). Un `Clone` scritto puo' usare `inherited()` per
partire dalla copia di default di una base? No: la copia di default non e' un metodo della base.
Per comporla si scrive `result := C()` e si copiano a mano gli attributi, oppure si chiama `Clone()`
degli attributi. Le condivisioni fra il `Clone` scritto e il resto della copia profonda non si
conservano (il metodo non vede la mappa): limite documentato.

### D4. `o.Clone()` senza il metodo
`instanceObj::load` arriva al ramo "nome non membro" (dove oggi provano gli accessori, poi l'errore):
per il nome `Clone`, se la classe non ha `Clone`, restituisce un `metodoLegato` su un `cppFunc`
built-in di copia (`Clone` registrato in `NATIVE_METHODS(instance)` o costruito a mano), cosi'
`o.Clone()` e `var any f := o.Clone` funzionano come per i metodi built-in. Il ramo e' gia' fuori dal
percorso veloce (`LOADX` con cache non ci arriva mai), quindi non costa niente alle altre letture.
`v.Dict` di un'istanza senza `Clone` non elenca `Clone` (come il default di `Eq`). In un metodo il
nome nudo `Clone()` passa da `loadDirect`, che non conosce la copia di default: senza un `Clone`
definito si scrive `this.Clone()` (come per gli accessori, che il nome nudo non usa).

### D5. I metodi built-in di array, dict, tuple
`BUILTIN_FUNC(any, Clone, ())` in `NATIVE_METHODS(array)`, `(dict)`, `(tuple)`: chiamano
`cloneProfondo` sul ricevente con una mappa nuova. Il risultato e' del tipo del ricevente (un array
marcato `array[int]` da' un array marcato `array[int]`); il tipo di ritorno dichiarato e' `any`
perche' la firma del built-in e' unica per il tipo. Sono puri (`bi_puro` a livello di file): un
`Clone` built-in crea valori nuovi come `Keys()`, ma se incontra un'istanza con un `Clone` scritto
non puro, la chiamata implicita non e' controllata nel contesto puro (la lacuna gia' documentata per
le chiamate implicite).

### D6. p-code vecchio
Nessun pcode e nessun formato cambiano. Un `.pcd` vecchio che chiama `a.Clone()` oggi si ferma con
`array: method 'Clone' not found` e dopo questa change funziona: un errore che diventa un comportamento,
come per `Eq`. Un `.pcd` vecchio con una classe che ha un membro `Clone` di un'altra forma (`var int
Clone`, `proc Clone()`) si ferma alla chiusura della classe con l'errore di forma, come per `Eq`.
Deciso dal proprietario (2026-12-19): si rifiuta, ignorando l'incompatibilita' con il p-code vecchio,
perche' non ci sono ancora programmi in giro compilati per questo interprete. L'alternativa scartata
era considerare speciale solo un `Clone` della forma giusta (compatibile, ma un errore di forma non
sarebbe stato segnalato).

## Risks / Trade-offs

- **Un `Clone` scritto che non termina o lancia** interrompe tutta la copia profonda: l'errore passa
  com'e', la copia parziale si perde (nessun effetto sull'originale).
- **Il costo di una copia profonda** e' proporzionale a tutto cio' che si raggiunge: un array di
  istanze che puntano a un grande grafo lo copia tutto. E' la semantica scelta; la copia superficiale
  e' fuori da questa change.
- **GC durante la copia** (D1): da misurare; un errore qui e' un crash, non un messaggio.
- **Condivisione dentro un `Clone` scritto** non conservata (D3).

## Open Questions

(nessuna)
