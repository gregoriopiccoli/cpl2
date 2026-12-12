# Spec Delta

## MODIFIED Requirements

### Requirement: I tipi datetime e clocktime

I tipi `datetime` e `clocktime` SHALL stamparsi con il loro nome e, con `--typecheck` e in `is`,
accettare solo valori del proprio tipo (e `nil` salvo `T!`). Una `date` SHALL NOT essere
promossa a `datetime` in un'assegnazione.

#### Scenario: is
- **WHEN** il programma esegue `? (#10:00# is clocktime)`, `? (#2026-10-11 10:00# is datetime)` e `? (#2026-10-11# is datetime)`
- **THEN** stampa `true`, `true` e `false`

#### Scenario: check di tipo
- **WHEN** con `--typecheck` il programma esegue `var datetime x := #2026-10-11#`
- **THEN** l'esecuzione fallisce con `x: value 2026-10-11 is not compatible with type datetime`

#### Scenario: stampa del tipo
- **WHEN** il programma dichiara `type datetime a` e `type clocktime! b` e li stampa
- **THEN** stampa `datetime` e `clocktime!`
