## ADDED Requirements

### Requirement: Clone copia un dict in profondita'
`d.Clone()` SHALL restituire un nuovo dict con le stesse chiavi, lo stesso marchio di `d` e i valori
copiati in profondita', con le regole e la conservazione delle condivisioni di `a.Clone()`
(`array-methods`).

#### Scenario: copia di un dict
- **WHEN** il programma esegue `var dict[any] d := {"a": [1]}`, `var dict[any] e := d.Clone()`, `e["a"].Append(2)`, `e["b"] := 3`, `? d.Len, " ", d["a"], " ", e["a"]`
- **THEN** stampa `1 [1] [1,2]`
