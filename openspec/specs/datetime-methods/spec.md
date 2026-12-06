# datetime-methods Specification

## Purpose

I metodi dei tipi `datetime` e `clocktime`: parti, spostamenti, distanze e `Format` con i token dell'ora.

## Requirements

### Requirement: Le parti di un datetime e di un clocktime

Un `datetime` SHALL avere `Year()`, `Month()`, `Day()`, `Hour()`, `Minute()`, `Second()`,
`Millisecond()`, `DayOfWeek()` (ISO, 1 = lunedi'), `DayOfYear()`, `IsLeapYear()` e
`DaysInMonth()`, con i significati di `date` per la parte di calendario; `Date()` SHALL dare la
sua `date` e `Time()` il suo `clocktime`. Un `clocktime` SHALL avere `Hour()`, `Minute()`,
`Second()` e `Millisecond()`.

#### Scenario: parti di un datetime
- **WHEN** il programma esegue `var datetime x := #2026-10-11 10:30:15.250#` e stampa `x.Year()`, `x.Month()`, `x.Day()`, `x.Hour()`, `x.Minute()`, `x.Second()`, `x.Millisecond()`, `x.DayOfWeek()`, `x.DayOfYear()`
- **THEN** stampa `2026`, `10`, `11`, `10`, `30`, `15`, `250`, `7`, `284`

#### Scenario: data e ora di un datetime
- **WHEN** il programma esegue `? #2026-10-11 10:30#.Date()` e `? #2026-10-11 10:30#.Time()`
- **THEN** stampa `2026-10-11` e `10:30:00`

#### Scenario: parti di un clocktime
- **WHEN** il programma esegue `? #23:59:58.007#.Hour()`, `.Minute()`, `.Second()`, `.Millisecond()` sullo stesso letterale
- **THEN** stampa `23`, `59`, `58`, `7`

### Requirement: Spostare un datetime

`AddDays(n)`, `AddMonths(n)` e `AddYears(n)` di un `datetime` SHALL spostare la data come i
metodi di `date` (il giorno che non esiste diventa l'ultimo del mese) lasciando l'ora;
`AddHours`, `AddMinutes`, `AddSeconds` e `AddMilliseconds` SHALL sommare la durata, anche
attraversando giorni, mesi e anni. Un risultato fuori dagli anni 0000-9999 SHALL essere
l'errore `<metodo>: data fuori dall'intervallo 0000-9999`.

#### Scenario: mese senza il giorno
- **WHEN** il programma esegue `? #2026-01-31 08:15#.AddMonths(1)`
- **THEN** stampa `2026-02-28 08:15:00`

#### Scenario: ore che cambiano giorno
- **WHEN** il programma esegue `? #2024-01-31 23:30#.AddHours(1)` e `? #2024-01-01 00:00#.AddMilliseconds(-1)`
- **THEN** stampa `2024-02-01 00:30:00` e `2023-12-31 23:59:59.999`

#### Scenario: fuori intervallo
- **WHEN** il programma esegue `? #9999-12-31 23:00#.AddHours(1)`
- **THEN** l'esecuzione fallisce con `AddHours: data fuori dall'intervallo 0000-9999`

### Requirement: Spostare un clocktime

`AddHours`, `AddMinutes`, `AddSeconds` e `AddMilliseconds` di un `clocktime` SHALL sommare la
durata modulo 24 ore, girando attorno alla mezzanotte in entrambe le direzioni.

#### Scenario: giro della mezzanotte
- **WHEN** il programma esegue `? #23:00#.AddHours(2)`, `? #00:30#.AddHours(-1)` e `? #10:00#.AddMinutes(1500)`
- **THEN** stampa `01:00:00`, `23:30:00` e `11:00:00`

### Requirement: Distanza fra istanti e fra ore

`DaysTo(other)`, `SecondsTo(other)` e `MillisecondsTo(other)` di un `datetime`, e `SecondsTo`,
`MillisecondsTo` di un `clocktime`, SHALL dare il tempo da questo valore a `other` (negativo se
`other` viene prima), troncato verso zero. Per `datetime` `DaysTo` conta i giorni interi
trascorsi. Un risultato che non sta in un `int` a 32 bit SHALL essere l'errore
`<metodo>: risultato fuori dall'intervallo di int`.

#### Scenario: differenze di un datetime
- **WHEN** il programma esegue con `x := #2026-10-11 10:30:15.250#` e `y := #2026-10-12 09:00#` `? x.DaysTo(y)`, `? x.SecondsTo(y)`, `? x.MillisecondsTo(y)` e `? y.SecondsTo(x)`
- **THEN** stampa `0`, `80984`, `80984750` e `-80984`

#### Scenario: differenza di un clocktime
- **WHEN** il programma esegue `? #10:00#.SecondsTo(#09:59:30#)`
- **THEN** stampa `-30`

#### Scenario: oltre l'int
- **WHEN** il programma esegue `? #1950-01-01 00:00#.SecondsTo(#2026-01-01 00:00#)`
- **THEN** l'esecuzione fallisce con `SecondsTo: risultato fuori dall'intervallo di int`

### Requirement: Format di datetime e clocktime

`Format(pattern)` di un `datetime` e di un `clocktime` SHALL seguire le regole di `date.Format`
(token piu' lungo, `[...]` copiato, ogni altro byte copiato) con in piu' i token `HH`/`H` (ore
0-23), `mm`/`m` (minuti), `ss`/`s` (secondi) e `SSS` (millisecondi); un `clocktime` SHALL
copiare come testo i token della data. Senza pattern o con `nil` SHALL usare
`YYYY-MM-DD HH:mm:ss` e `HH:mm:ss`. `date.Format` SHALL NOT riconoscere i token dell'ora.

#### Scenario: pattern con l'ora
- **WHEN** il programma esegue `? #2026-10-11 09:05:07.030#.Format("DD/MM/YYYY H:mm:ss.SSS")`
- **THEN** stampa `11/10/2026 9:05:07.030`

#### Scenario: default
- **WHEN** il programma esegue `? #2026-10-11 09:05:07.030#.Format()` e `? #09:05#.Format()`
- **THEN** stampa `2026-10-11 09:05:07` e `09:05:00`

#### Scenario: date ignora l'ora
- **WHEN** il programma esegue `? #2026-10-11#.Format("YYYY HH:mm")`
- **THEN** stampa `2026 HH:mm`

### Requirement: Firme ed errori dei metodi di datetime e clocktime

I metodi SHALL seguire il protocollo dei built-in (argomenti posizionali o per nome, check di
tipo sempre attivo, parametri numerici `int!`); un nome sconosciuto SHALL dare
`<tipo>: method '<nome>' not found` e un'assegnazione `<tipo>: i metodi non si assegnano`. Un
letterale SHALL poter essere il ricevente.

#### Scenario: firma
- **WHEN** il programma esegue `? #10:00#.AddHours`
- **THEN** stampa `<func clocktime clocktime.AddHours(int! hours) -- built-in>`

#### Scenario: metodo sconosciuto
- **WHEN** il programma esegue `? #2026-10-11 10:00#.Pippo()`
- **THEN** l'esecuzione fallisce con `datetime: method 'Pippo' not found`
