# Spec Delta

## MODIFIED Requirements

### Requirement: Distanza fra istanti e fra ore

`DaysTo(other)`, `SecondsTo(other)` e `MillisecondsTo(other)` di un `datetime`, e `SecondsTo`,
`MillisecondsTo` di un `clocktime`, SHALL dare il tempo da questo valore a `other` (negativo se
`other` viene prima), troncato verso zero. Per `datetime` `DaysTo` conta i giorni interi
trascorsi. Il risultato SHALL essere sempre esatto: con le date in `0000-9999` ogni distanza, anche
in millisecondi, sta in un `int` a 64 bit.

#### Scenario: differenze di un datetime
- **WHEN** il programma esegue con `x := #2026-10-11 10:30:15.250#` e `y := #2026-10-12 09:00#` `? x.DaysTo(y)`, `? x.SecondsTo(y)`, `? x.MillisecondsTo(y)` e `? y.SecondsTo(x)`
- **THEN** stampa `0`, `80984`, `80984750` e `-80984`

#### Scenario: differenza di un clocktime
- **WHEN** il programma esegue `? #10:00#.SecondsTo(#09:59:30#)`
- **THEN** stampa `-30`

#### Scenario: oltre l'int
- **WHEN** il programma esegue `? #1950-01-01 00:00#.SecondsTo(#2026-01-01 00:00#)`
- **THEN** stampa `2398377600`
