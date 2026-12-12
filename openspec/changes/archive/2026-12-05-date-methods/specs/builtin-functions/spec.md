## ADDED Requirements

### Requirement: MakeDate costruisce una data dalle parti

`MakeDate(not int year, not int month, not int day)` SHALL restituire la data con quell'anno,
mese e giorno. Una combinazione che non è una data valida del calendario gregoriano, o un anno
fuori da 0000–9999, SHALL far fallire l'esecuzione con
`MakeDate: data non valida: <anno>-<mese>-<giorno>`.

#### Scenario: data valida
- **WHEN** il programma esegue `? MakeDate(2026, 10, 11)`
- **THEN** stampa `2026-10-11`

#### Scenario: parti calcolate
- **WHEN** il programma esegue `var int m := 2` e `? MakeDate(2024, m, 29).DayOfWeek()`
- **THEN** stampa `4`

#### Scenario: data non valida
- **WHEN** il programma esegue `? MakeDate(2026, 2, 30)`
- **THEN** l'esecuzione fallisce con `MakeDate: data non valida: 2026-2-30`

#### Scenario: firma
- **WHEN** il programma esegue `? MakeDate`
- **THEN** stampa `<func date builtin.MakeDate(not int year, not int month, not int day) -- built-in>`
