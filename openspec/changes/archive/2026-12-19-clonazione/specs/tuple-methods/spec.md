## ADDED Requirements

### Requirement: Clone copia una tupla in profondita'
`t.Clone()` SHALL restituire una nuova tupla della stessa lunghezza con gli elementi copiati in
profondita', con le regole e la conservazione delle condivisioni di `a.Clone()` (`array-methods`).

#### Scenario: copia di una tupla
- **WHEN** il programma esegue `var any t := |1, [2]|`, `var any u := t.Clone()`, `u[1].Append(3)`, `? t, " ", u`
- **THEN** stampa `|1,[2]| |1,[2,3]|`
