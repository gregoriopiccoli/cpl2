# Spec Delta

## MODIFIED Requirements

### Requirement: Appartenenza ai tipi semplici

Un valore SHALL appartenere a `int`, `str`, `bool`, `float`, `date` solo se è rispettivamente un
intero, una stringa, un booleano, un float, una data. Nessuna conversione SHALL essere applicata.

#### Scenario: Tipo giusto e tipo sbagliato

- **WHEN** vengono eseguiti `? (1 is int)`, `? ("a" is str)`, `? (true is bool)`, `? (1 is str)`, `? ("1" is int)`, `? (true is int)`
- **THEN** l'output è, riga per riga, `true`, `true`, `true`, `false`, `false`, `false`

#### Scenario: Tipo float

- **WHEN** viene eseguito `? (1 is float)`
- **THEN** l'output è `false` e il programma non si ferma con `not impl!`

#### Scenario: Tipo date

- **WHEN** vengono eseguiti `? (#20261011 is date)`, `? (1 is date)` e `? (#20261011 is int)`
- **THEN** l'output è, riga per riga, `true`, `false`, `false`
