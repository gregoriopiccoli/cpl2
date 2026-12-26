## Why
Con gli enum di una classe modellati, `verify` sapeva il tipo di `genere` ma non il valore: `Persona(Persona.sesso.maschio)` non dimostrava di essere nello stato `Uomo`. Mancavano tre cose: quale valore di un enum contiene una variabile, che cosa fa un costruttore con `Init`, e quali attributi restano dopo una chiamata.

## What Changes
- **Valori degli enum:** `=`, `<>` e `switch` fra valori dello stesso enum si decidono, anche dopo un `if` e per le costanti del modulo. Il controesempio scrive il valore: `k = colore.blu`.
- **Costruttori:** `C(args)` esegue gli inizializzatori e `Init` sull'oggetto nuovo. Gli argomenti si controllano (`pre of C.Init`, `type of k`, `arguments of C.Init`).
- **Attributi dopo una chiamata:** una chiamata risolta cambia solo gli attributi con un nome che il codice chiamato puo' scrivere; prima li cambiava tutti.

## Capabilities

### New Capabilities

### Modified Capabilities
- `contract-verifier`: i valori degli enum, la costruzione con `Init`, gli attributi dopo una chiamata, l'invariante alla costruzione.

## Impact
- `verify.cpp`, i test di `verify` (`enum_casuali.py` in `verify_test.sh`), i manuali `verify` e `stati nelle classi`, `verify.cpl`, `AGENTS.md`. Interprete, compilatore e p-code non cambiano.
- Un obbligo prima `not proved` puo' diventare `refuted`: `verify` esce con 1 dove usciva con 0. Nessun `.ver` di prima cambia.
