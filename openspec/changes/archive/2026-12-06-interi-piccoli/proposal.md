## Why

Ogni intero calcolato passa da `GC::add()` (registrazione, conteggio del pacer, possibile
`collect()`), poi dallo sweep e da `reclaim`, anche quando torna dalla lista di riciclo. Gli interi
piccoli sono di gran lunga i piu' frequenti: in `fib(30)` circa due terzi degli interi creati sono
`n-1`/`n-2`, quasi sempre fra 0 e 20. In piu' la creazione e' scritta in tre modi diversi:
`new intObj(v)` in 18 punti, il riciclo copiato a mano in `plus`/`minus`/`uminus`, e un
`nuovoInt` che usa solo l'iteratore di array perche' e' definito dopo `basetypes.cpp`.

## What Changes

- Un solo punto di creazione degli interi, `nuovoInt(v)`, definito accanto a `theIntRecycler` in
  `basetypes.cpp`/`basetypes.h` cosi' che lo veda anche l'aritmetica.
- `nuovoInt` restituisce un oggetto di una **tabella degli interi da -1 a 20**, creati una volta
  all'avvio e mai liberati durante l'esecuzione; fuori dalla tabella usa la lista di riciclo e, se
  vuota, `new intObj`.
- Tutti i `new intObj(...)` dell'interprete passano a `nuovoInt`: le operazioni intere (`+ - *
  / div mod`, meno unario, che oggi riciclano solo in parte), le costanti `INT_CONST`, i built-in
  (`RETURN_INT`, default), l'iteratore. Restano `new intObj` la sonda del modello dei tipi
  (`theIntSonda`) e i "C++ equivalenti" di `--test`/`-t`, che sono il riferimento delle misure.
- La tabella si rilascia in `releaseSysObjs` con gli altri oggetti di sistema, cosi' `--gc` non la
  elenca e il report finale non compare quando non e' richiesto.

Nessun comportamento osservabile cambia: gli interi sono gia' immutabili (nessuno scrive `value`
fuori dal riciclo) e gia' condivisi (`INT_CONST` usa lo stesso oggetto a ogni esecuzione), nessun
confronto fra interi avviene per indirizzo.

## Capabilities

### New Capabilities

Nessuna.

### Modified Capabilities

Nessuna: e' un cambiamento di implementazione e di prestazioni, i requisiti non cambiano
(`skip_specs: true`).

## Impact

- `basetypes.h`/`basetypes.cpp`: `nuovoInt`, la tabella, l'aritmetica intera.
- `interpreter.cpp`: le chiamate a `new intObj`, il vecchio `nuovoInt` statico, `releaseSysObjs`.
- `AGENTS.md`: una riga su come si crea un intero.
- Misure con callgrind su `fib(30)`, `cnt` e il ciclo di `Append`, prima e dopo.
