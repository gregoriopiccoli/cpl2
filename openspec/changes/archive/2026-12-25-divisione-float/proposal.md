## Why
Nel vecchio cpl `7 / 2` era `3.5`; in cpl2 era `3`, come `div`: un sorgente portato da li' dava un altro risultato senza nessun errore. Mancavano anche l'arrotondamento a un numero di decimali e i numeri casuali.

## What Changes
- **BREAKING** (solo per i sorgenti ricompilati): `/` fra due `int` da' un `float`. `div` resta la divisione intera.
- `math.Round(x, digits)`: un `float` con `digits` decimali; senza `digits` resta un `int`.
- `math.Rand(range)` e `math.Randomize(seed)`.

## Impact
- Spec: `interpreter-pcodes`, `math-module`, `contract-verifier`, `pure-functions`.
- Pcode nuovo `FDIV` (176), nessuna versione nuova: un `.pcd` di prima ha `DIV` e continua a dare l'intero.
- Codice: `cpl2.gram`, `pcodes.*`, `interpreter.cpp`, `cpl2_math.h`, `cpl2_auto.h`, `traduci.c`, `misto.c`, `verify.cpp`.
