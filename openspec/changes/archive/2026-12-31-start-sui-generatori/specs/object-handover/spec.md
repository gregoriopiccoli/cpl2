## ADDED Requirements

### Requirement: yield in un thread cede
In un generatore lanciato con `start`, `yield` SHALL cedere il valore come `Send`. Gli argomenti SHALL essere ceduti come per ogni `start`.

#### Scenario: un array usato dopo
- **WHEN** il corpo esegue `yield a` e poi `a.Append(1)`
- **THEN** con `start` chi legge riceve `a` e poi un errore che dice che il valore e' stato spedito alla riga di `yield`

#### Scenario: senza start
- **WHEN** lo stesso generatore si usa senza `start`
- **THEN** `a.Append(1)` funziona
