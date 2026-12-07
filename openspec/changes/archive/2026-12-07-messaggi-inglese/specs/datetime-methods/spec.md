# Spec Delta

## MODIFIED Requirements

### Requirement: Spostare un datetime

`AddDays(n)`, `AddMonths(n)` e `AddYears(n)` di un `datetime` SHALL spostare la data come i
metodi di `date` (il giorno che non esiste diventa l'ultimo del mese) lasciando l'ora;
`AddHours`, `AddMinutes`, `AddSeconds` e `AddMilliseconds` SHALL sommare la durata, anche
attraversando giorni, mesi e anni. Un risultato fuori dagli anni 0000-9999 SHALL essere
l'errore `<metodo>: date out of range 0000-9999`.

#### Scenario: mese senza il giorno
- **WHEN** il programma esegue `? #2026-01-31 08:15#.AddMonths(1)`
- **THEN** stampa `2026-02-28 08:15:00`

#### Scenario: ore che cambiano giorno
- **WHEN** il programma esegue `? #2024-01-31 23:30#.AddHours(1)` e `? #2024-01-01 00:00#.AddMilliseconds(-1)`
- **THEN** stampa `2024-02-01 00:30:00` e `2023-12-31 23:59:59.999`

#### Scenario: fuori intervallo
- **WHEN** il programma esegue `? #9999-12-31 23:00#.AddHours(1)`
- **THEN** l'esecuzione fallisce con `AddHours: date out of range 0000-9999`

### Requirement: Distanza fra istanti e fra ore

`DaysTo(other)`, `SecondsTo(other)` e `MillisecondsTo(other)` di un `datetime`, e `SecondsTo`,
`MillisecondsTo` di un `clocktime`, SHALL dare il tempo da questo valore a `other` (negativo se
`other` viene prima), troncato verso zero. Per `datetime` `DaysTo` conta i giorni interi
trascorsi. Un risultato che non sta in un `int` a 32 bit SHALL essere l'errore
`<metodo>: result out of int range`.

#### Scenario: differenze di un datetime
- **WHEN** il programma esegue con `x := #2026-10-11 10:30:15.250#` e `y := #2026-10-12 09:00#` `? x.DaysTo(y)`, `? x.SecondsTo(y)`, `? x.MillisecondsTo(y)` e `? y.SecondsTo(x)`
- **THEN** stampa `0`, `80984`, `80984750` e `-80984`

#### Scenario: differenza di un clocktime
- **WHEN** il programma esegue `? #10:00#.SecondsTo(#09:59:30#)`
- **THEN** stampa `-30`

#### Scenario: oltre l'int
- **WHEN** il programma esegue `? #1950-01-01 00:00#.SecondsTo(#2026-01-01 00:00#)`
- **THEN** l'esecuzione fallisce con `SecondsTo: result out of int range`

### Requirement: Firme ed errori dei metodi di datetime e clocktime

I metodi SHALL seguire il protocollo dei built-in (argomenti posizionali o per nome, check di
tipo sempre attivo, parametri numerici `int!`); un nome sconosciuto SHALL dare
`<tipo>: method '<nome>' not found` e un'assegnazione `<tipo>: methods cannot be assigned`. Un
letterale SHALL poter essere il ricevente.

#### Scenario: firma
- **WHEN** il programma esegue `? #10:00#.AddHours`
- **THEN** stampa `<func clocktime clocktime.AddHours(int! hours) -- built-in>`

#### Scenario: metodo sconosciuto
- **WHEN** il programma esegue `? #2026-10-11 10:00#.Pippo()`
- **THEN** l'esecuzione fallisce con `datetime: method 'Pippo' not found`
