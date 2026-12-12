## ADDED Requirements

### Requirement: WithTime da' un datetime

`d.WithTime(clocktime t)` di una `date` SHALL dare il `datetime` di quella data all'ora `t`;
senza argomento o con `nil` SHALL usare la mezzanotte. Un argomento che non e' un `clocktime`
SHALL essere un errore di tipo del built-in.

#### Scenario: con l'ora
- **WHEN** il programma esegue `? #2026-10-11#.WithTime(#10:30#)`
- **THEN** stampa `2026-10-11 10:30:00`

#### Scenario: mezzanotte
- **WHEN** il programma esegue `? #2026-10-11#.WithTime()` e `? (#2026-10-11#.WithTime() = #2026-10-11#)`
- **THEN** stampa `2026-10-11 00:00:00` e `true`
