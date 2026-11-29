# Proposal

## Why

`LOADX nome` / `STOREX nome` (gli accessi qualificati `e.nome`: `q1.i`, `p.x`, `p.sposta()`)
cercano sempre il nome in una hash map, con una chiamata virtuale a `load`/`store`.
Dopo `layout-istanze` ogni membro di una classe ha la stessa posizione in tutte le istanze, e
i nomi di un modulo hanno posizioni stabili: e' la condizione posta da `purelexical.cpl`
13.3-13.4 per l'**inline cache**: ogni riga di p-code ricorda la posizione trovata l'ultima
volta e, se il contenitore che vede ha lo stesso nome in quella posizione, legge o scrive lo
slot senza cercare. In un programma reale quasi ogni riga vede sempre la stessa classe o lo
stesso modulo, quindi la cache azzecca quasi sempre.

## What Changes

- `LOADX` e `STOREX` ricordano, per ogni riga di p-code (cioe' per ogni oggetto pcode caricato),
  l'ultima posizione in cui hanno trovato il nome.
- All'esecuzione, se il valore in cima alla pila e' un contenitore leggibile per posizione e in
  quella posizione ha proprio quel nome, gia' dichiarato (o materializzato, per un'istanza),
  `LOADX` legge lo slot e `STOREX` lo assegna con le regole di `STORE` (promozione int ->
  float, check di tipo con `--typecheck`). Altrimenti si fa l'accesso per nome di oggi e si
  aggiorna la posizione ricordata.
- Il controllo e' lo stesso di `LOAD_LOCAL`/`STORE_LOCAL` (nome uguale nello slot, slot
  dichiarato): una cache sbagliata o vecchia costa solo la ricerca per nome, il risultato e'
  sempre quello di oggi. Non serve confrontare la classe o il layout.
- Le classi (`C.metodo` restituisce un metodo non legato, non lo slot) e il contenitore dei
  builtin non sono leggibili per posizione: per loro `LOADX`/`STOREX` restano per nome.
- Su un'istanza appena creata il campo non e' ancora materializzato: la prima lettura passa per
  nome (e lo materializza), ma la cache non viene ricalcolata se la posizione ricordata ha gia'
  quel nome, quindi non si aggiunge una seconda ricerca.
- Nessuna modifica a compilatore, grammatica, formato `.pcd` o operandi di `LOADX`/`STOREX`.

Fuori da questo change: posizioni presunte emesse dal compilatore (`LOADX nome ~pos`,
`purelexical.cpl` 14.2), quickening dei moduli congelati, accesso posizionale ai nomi del
proprio modulo (`LOAD_MODULE`).

## Capabilities

### New Capabilities
- `qualified-access`: comportamento di `LOADX`/`STOREX` (accesso `e.nome` a moduli, istanze,
  classi) e garanzia che la cache in linea non cambi mai il risultato rispetto all'accesso per
  nome.

### Modified Capabilities
(nessuna)

## Impact

- `cplobject.h`: un metodo virtuale in `obj` che restituisce il contenitore leggibile per
  posizione (`nullptr` per default).
- `pcodeinterp.h`, `interpreter.cpp`: `pcodeLoadX`/`pcodeStoreX` con il campo della cache
  (`mutable`, `exec` e' `const`); `contextObj` restituisce se stesso, `classObj` e
  `builtInContainer` `nullptr`.
- Test: nuovo test con accessi qualificati ripetuti a istanze di classi diverse dalla stessa
  riga (cache che sbaglia), modulo importato letto e scritto, classe, builtin tramite modulo;
  `./runtest` verde.
- Prestazioni: micro-benchmark con accessi ripetuti alla stessa istanza e a un modulo
  importato, prima e dopo; il benchmark a oggetti precedente e `fib(32)` non devono peggiorare.
- `AGENTS.md`: sezione "Wiring" e la parte su `LOADX`/`STOREX`.
