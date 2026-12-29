## MODIFIED Requirements

### Requirement: Una riga alla volta

Un `ResultSet[T]` SHALL essere un `Iterable[T]` e leggere le righe quando servono, senza tenere quelle gia' date. `Eof()` SHALL dire se sono finite, `Next()` SHALL dare la prossima, e un errore dopo l'ultima; un `for each` SHALL scorrerlo direttamente.

#### Scenario: un milione di righe
- **WHEN** un `for each` scorre un milione di righe senza conservarle
- **THEN** la memoria usata non cresce con il numero delle righe

#### Scenario: due righe
- **WHEN** un programma tiene il risultato di due `Next()` consecutive
- **THEN** sono due oggetti diversi, ognuno con la sua riga
