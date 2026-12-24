# Proposta: ??, la stampa che non va a capo

## Why

`?` va sempre a capo: per comporre una riga in un ciclo bisogna accumulare una stringa.

## What Changes

- `?? e1, ..., en` stampa come `?`, senza andare a capo.
- `??` si riconosce solo a inizio istruzione: altrove `?` resta il tipo `any`.
- In una func `pure` e' un errore, come `?`.

## Capabilities

### New Capabilities

- `print-statement`: l'istruzione `??`.

### Modified Capabilities

(nessuna)

## Impact

- Un p-code nuovo, `PRINT_CONT` (166): nessun cambio di `PCODE_VERSIONE`, i `.pcd` esistenti si eseguono come prima.
- `parser.c`, `cpl2.gram`, `interpreter.cpp`, `misto.c`, `traduci.c`, `verify.cpp`, `elaborate.cpp`.
