## ADDED Requirements

### Requirement: Dedurre dal tipo di un generatore

Da un argomento generatore per un parametro `generator[T]` l'inferenza SHALL dedurre `T` dal tipo dei suoi elementi.

#### Scenario: primi n
- **WHEN** `func [T] T primi(generator[T] g, int n) generator` e' chiamata con `primi(pari(), 3)`
- **THEN** il risultato e' un `generator[int]`
