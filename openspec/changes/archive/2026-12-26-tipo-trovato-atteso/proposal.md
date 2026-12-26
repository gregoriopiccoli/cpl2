## Why
`c2:40: type of c refuted` dice che un tipo non va bene, ma non quale tipo e' arrivato ne' quale serviva: bisogna andarli a cercare nel sorgente. (Chiesto dal proprietario, 2026-12-26.)

## What Changes
- Sotto un obbligo di tipo (`type of x`, `argument p of f`) confutato o non dimostrato `verify` stampa `  found <tipo>, expected <tipo>`.

## Capabilities

### New Capabilities

### Modified Capabilities
- `contract-verifier`: la riga nuova del rapporto.

## Impact
- `verify.cpp`, i `.ver`, i manuali `verify`, `tipi con with`, `ipc`. Esiti, conteggi e codice d'uscita non cambiano. Interprete e p-code non cambiano.
