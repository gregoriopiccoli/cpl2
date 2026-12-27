## ADDED Requirements

### Requirement: L'ora corrente

`time.ClockTime(utc := false)` SHALL dare l'ora corrente come `clocktime` e `time.DateTime(utc := false)` data e ora come `datetime`, con i millisecondi: del fuso del computer, o UTC con `utc := true`.

#### Scenario: ora locale
- **WHEN** il programma esegue `? time.DateTime().Format("YYYY-MM-DD HH:mm")`
- **THEN** stampa quello che `date '+%Y-%m-%d %H:%M'` da' nello stesso momento

#### Scenario: ora UTC
- **WHEN** il programma esegue `? time.ClockTime(utc := true).Hour()`
- **THEN** stampa l'ora di `date -u +%H`

### Requirement: I secondi dal 1970

`time.Seconds()` SHALL dare un `int`: i secondi passati dalla mezzanotte UTC del primo gennaio 1970.

#### Scenario: confronto con il sistema
- **WHEN** il programma esegue `? time.Seconds()`
- **THEN** stampa il numero di `date +%s` nello stesso momento

### Requirement: Fermarsi ad aspettare

`time.Sleep(milliseconds)` SHALL fermare il programma almeno per quel tempo, senza occupare il processore. Un valore negativo SHALL essere un errore a runtime.

#### Scenario: mezzo secondo
- **WHEN** il programma legge `time.Milliseconds()` prima e dopo `time.Sleep(500)`
- **THEN** la differenza e' almeno 500 e vicina a 500

#### Scenario: tempo negativo
- **WHEN** il programma esegue `time.Sleep(-1)`
- **THEN** l'errore a runtime e' `Sleep: milliseconds is negative`
