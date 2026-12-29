## ADDED Requirements

### Requirement: Next di File e Pipe

`Next()` di `File`, `MemFile` e `Pipe` SHALL fare quello che fa `Read()`: la prossima riga, un errore alla fine.

#### Scenario: una riga
- **WHEN** un `MemFile` contiene `a` e `b` su due righe e il programma chiama `Read()` e poi `Next()`
- **THEN** riceve `a` e poi `b`

#### Scenario: alla fine
- **WHEN** non ci sono altre righe e il programma chiama `Next()`
- **THEN** l'errore e' `Next: end of file`
