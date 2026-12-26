## Why
Un enum dichiarato in una classe era per `verify` un tipo sconosciuto: `genere = sesso.maschio` in un `with` dava `operand not proved`, e una scrittura sbagliata in un attributo di quel tipo non si vedeva. Spostare l'enum nel modulo bastava a far sparire il problema. (Chiesto dal proprietario, 2026-12-26.)

## What Changes
- L'enum di una classe non generica e' un tipo modellato come quello del modulo: nei tipi di attributi, parametri, variabili e alias, in `is` e `switch type`, nei `for each`, anche ereditato e da un altro modulo letto.
- Le righe `found`/`expected` e `--types` lo scrivono `C.e`.

## Capabilities

### New Capabilities

### Modified Capabilities
- `contract-verifier`: `type of x` per gli enum di una classe.

## Impact
- `verify.cpp`, i test di `verify`, il manuale `verify`, `verify.cpl`. Interprete, compilatore e p-code non cambiano.
