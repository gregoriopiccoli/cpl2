# Proposal

## Why

`./verify --all deptypes` non riusciva a dimostrare l'esempio di `deptypes.cpl` (la classe
generica `class [T, int dim] vector` della change parametri-valore), anche se è corretto:

- riga 7, `var int l := values.Len` con `proc Init(T values ...)`: `type of l not proved`. Per
  `verify` il parametro variadico era un valore qualunque non nil, senza sapere che è un array, e
  `values.Len` (`LOADX Len`) era una chiamata opaca con un risultato qualsiasi;
- `l > dim` e `dim - 1`: `operand`/`overflow not proved`, perché `dim` (`LOAD_PARTIPO "vector
  dim"`) era opaco, mentre l'istanziazione garantisce che sia un `int` non nil.
- riga 41, `p(v1, v3)` con `v1 : vector[int,10]` e `v3 : vector[int,20]`: l'interprete si ferma con
  `cannot infer n of proc deptypes.p: 10 and 20`, `verify` non diceva niente. `GENERIC_INST` era
  opaco, uno slot dichiarato `vector[int,10]` rendeva il valore arbitrario, e ogni chiamata rendeva
  arbitrarie tutte le variabili del modulo.

## What Changes

- **Parametri variadici**: in `verify` un parametro `T v ...` è del genere `#array` e `T d*` del
  genere `#dict`, e all'ingresso dell'unità non è mai nil. Lo slot resta del tipo dichiarato
  `array[T]`/`dict[T]` **senza** `!`, come nell'interprete: un `v := nil` nel corpo non è un errore.
- **L'accessore `Len`**: `LOADX Len` su un valore del genere `#str`, `#array`, `#dict` o `#tuple`
  dà un `int` non nil e `>= 0`, senza gli effetti di una chiamata (l'accessore non esegue codice
  cpl2). Il valore è approssimato (non dipende dagli ingressi), quindi non porta mai a un
  `refuted`. Su un nil il cammino assume che non ci sia errore, come per gli altri controlli.
- **Parametri valore nei metodi delle classi generiche**: `LOAD_PARTIPO "<Classe> <nome>"` di un
  parametro valore il cui tipo dichiarato è `int`, `bool` o un tipo base con un genere (`str`,
  date e ore) è un **ingresso** dell'unità: un valore di quel tipo, mai nil, lo stesso in tutta
  l'unità, stampato nei controesempi (`dim = 0`). Un tipo `with`, un'unione o un enum restano
  opachi, come `n` nel corpo di una func generica (`LOAD n`).
- **Istanziazioni delle classi generiche del modulo**: `vector[int,10]` (`GENERIC_INST` sul
  template) è un tipo che ricorda i suoi argomenti, `vector[int,10]()` un'istanza esatta di quella
  classe, e uno slot dichiarato con un'istanziazione tiene il valore com'è (nessun adattamento,
  nessun codice nel controllo).
- **Obbligo `type of x` su un'istanziazione**: un'istanza esatta di un'istanziazione nota scritta
  in uno slot dichiarato con un'altra (`var vector[int,10] v := vector[int,20]()`) è `refuted`, come
  l'errore di `-c` dell'interprete; con lo stesso template e gli stessi argomenti non si elenca; un
  argomento di tipo che `verify` non sa confrontare (un alias, un'unione) la rende `not proved`.
  Vale anche dentro le func e le proc: lo slot di una variabile del modulo ha l'istanziazione con
  cui il modulo l'ha dichiarata, e il template letto con `LOAD_MODULE` resta un template.
- **Obbligo `infer n of p`**: una chiamata senza argomenti di tipo (inferenza) a una func/proc
  generica del modulo con parametri valore, i cui parametri sono scritti `C[..., n, ...]`, chiede
  che i valori dedotti per `n` dalle istanze passate siano uguali. Confutato quando sono noti e
  diversi (10 e 20); un argomento nil non deduce niente; un argomento di cui non si sa
  l'istanziazione lo rende non dimostrato.
- **Variabili del modulo stabili**: una variabile del modulo che nessun codice fuori dal codice di
  modulo può scrivere (nessuna scrittura per nome o `@x` nei corpi di func, proc, classi e predicati
  `with`, nessun `STOREX` con quel nome, nessun `import` di un modulo non nativo) non diventa
  arbitraria dopo una chiamata nell'unità del modulo. Effetto collaterale voluto: in
  `test/verifica/freccia_contratti.cpl` il blocco `begin y >= 0 >> y = 3` ora è dimostrato (`y`
  vale 2 dal post di `f(2)`, le chiamate dopo non la toccano).
- **Interprete, al più un'istanziazione di un template per gerarchia** (decisione del 2026-12-18):
  una classe che eredita (o dichiara la conformità a) due istanziazioni diverse dello stesso template,
  `class D(vector[int,10], vector[int,20])`, si ferma a `ENDCLASS`. Prima era ammessa: i suoi metodi
  non potevano leggere `dim` (`dim is ambiguous`) e un'istanza di `D` in uno slot `vector[int,10]`
  faceva dedurre `n = 20` all'inferenza, quindi `verify` non poteva usare il tipo dichiarato. Un
  `.pcd` vecchio con una classe così ora si ferma: è un'eccezione esplicita alla regola sul p-code
  delle versioni precedenti.
- **Interprete, l'inferenza segue anche la conformità**: `deduciModello` visita anche le classi di
  cui si dichiara la conformità, come `derivaDa` per `-c`, così un'istanza che `-c` accetta in uno
  slot `vector[int,10]` deduce sempre 10 (prima non deduceva niente).
- **`verify`, il tipo dichiarato per i valori**: un valore letto da uno slot dichiarato con
  un'istanziazione (una variabile del modulo in una funzione o dopo una chiamata, un parametro
  `vector[int,10] a`) è nil (salvo `vector[...]!`) o un'istanza con quell'istanziazione; `infer n of
  p` tiene conto dei nil (due non nil: valori uguali; nessuno non nil: errore), e un parametro scritto
  in un'altra forma che nomina `n` (`array[vector[T,n]]`) lo rende non dimostrato. `valutaTipi`
  valuta le istanziazioni nei tipi dei parametri (prima un `INT_CONST` fermava l'unità).
- **`deptypes.cpl`**: `Slice` e `Storeslice` prendono `int! idx` (con `int idx` il `pre 0<=idx<dim`
  fallisce davvero su nil, e ora `verify` lo confuta); le note in fondo registrano lo stato.
- **Fixture**: in `test/verifica/tipi.cpl` l'esempio di valore opaco passa da `s.Len` a
  `s.At("a")` (`Len` ora è dimostrato) e si aggiungono i casi `Len` e variadici;
  `test/verifica/parametri_valore.cpl` aggiunge `Ultimo()` e la sua `.ver` è rigenerata;
  `test/verifica/inferenza_valori.cpl` nuovo; `freccia_contratti.ver` rigenerata.
- **Invariato**: grammatica, compilatore, formato del p-code. Nessun cambio di `PCODE_VERSIONE`.

Fuori da questa change: il parametro valore di una func generica (`LOAD n`), i parametri valore di
tipo `with` (il predicato non è modellato), gli altri accessori e metodi built-in, un obbligo
`operand` su `nil.Len`; l'inferenza dei parametri di tipo (`cannot infer T`: con due argomenti nil
l'interprete segnala `T` prima di `n`, e l'obbligo resta `infer n`).

## Capabilities

### New Capabilities

### Modified Capabilities
- `generic-classes`: al più un'istanziazione di ogni template in una gerarchia.
- `generic-inference`: la deduzione da un'istanza segue anche le classi di conformità.
- `contract-verifier`: parametri variadici, l'accessore `Len`, i parametri valore nei metodi delle
  classi generiche, le istanziazioni con gli obblighi `type of x` e `infer n of p`, le variabili del modulo stabili;
  lo scenario "valore opaco" di "Obblighi di tipo" usa `s.At("a")`.
