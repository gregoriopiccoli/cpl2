## ADDED Requirements

### Requirement: MakeDateTime e MakeClockTime costruiscono dalle parti

`MakeDateTime(year, month, day, hour:=0, minute:=0, second:=0, millisecond:=0)` SHALL dare un
`datetime` e `MakeClockTime(hour, minute:=0, second:=0, millisecond:=0)` un `clocktime`, con i
limiti dei letterali (anni 0000-9999, ore 0-23, minuti e secondi 0-59, millisecondi 0-999).
Parti non valide SHALL dare `MakeDateTime: data e ora non valida: <parti>` o
`MakeClockTime: ora non valida: <parti>`, con i numeri come dati.

#### Scenario: costruzione
- **WHEN** il programma esegue `? MakeDateTime(2026, 10, 11, 9, 5)` e `? MakeClockTime(23, 59, 59, 999)`
- **THEN** stampa `2026-10-11 09:05:00` e `23:59:59.999`

#### Scenario: parti non valide
- **WHEN** il programma esegue `? MakeClockTime(24)`
- **THEN** l'esecuzione fallisce con `MakeClockTime: ora non valida: 24:0:0.0`
