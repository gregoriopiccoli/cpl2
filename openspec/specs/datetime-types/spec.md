# datetime-types Specification

## Purpose

I letterali, i valori, la stampa, i confronti e i tipi `datetime` (istante: data e ora) e `clocktime` (ora del giorno), con i confronti misti fra `date` e `datetime`.

## Requirements

### Requirement: Letterale clocktime

Il compilatore SHALL riconoscere come costante `clocktime` un letterale `#...#` con un'ora nelle
forme `HH:MM`, `HH:MM:SS`, `HH:MM:SS.mmm`, `HHMM`, `HHMMSS` o `HHMMSS.mmm` (millisecondi sempre
di tre cifre) ed emettere `TIME_CONST` con nove cifre `HHMMSSmmm`, a zero le parti mancanti. Ore
SHALL essere 00-23, minuti e secondi 00-59; altrimenti `invalid time: <letterale>`, contato
nel codice d'uscita.

#### Scenario: forme dell'ora
- **WHEN** vengono compilati `? #10:00:23#`, `? #100023#`, `? #10:00#` e `? #1000#`
- **THEN** la compilazione riesce e producono `TIME_CONST 100023000`, `TIME_CONST 100023000`, `TIME_CONST 100000000` e `TIME_CONST 100000000`

#### Scenario: millisecondi
- **WHEN** vengono compilati `? #10:00:23.250#` e `? #100023.250#`
- **THEN** entrambi producono `TIME_CONST 100023250`

#### Scenario: valori fuori dai limiti
- **WHEN** viene compilato `? #24:00#`, `? #10:60#`, `? #10:00:60#` o `? #10:00:23.25#`
- **THEN** il compilatore segnala `invalid time` e il codice di uscita non e' 0

### Requirement: Letterale datetime

Il compilatore SHALL riconoscere come costante `datetime` un letterale `#...#` formato da una
data in una delle forme di `date`, un separatore che e' uno spazio o `T`, e un'ora nelle forme
di `clocktime`, ed emettere `DATETIME_CONST` con 17 cifre `YYYYMMDDHHMMSSmmm`. Una parte non
valida SHALL dare `invalid date and time: <letterale>`, contato nel codice d'uscita.

#### Scenario: forme miste
- **WHEN** vengono compilati `#1961-05-16 10:23:15#`, `#1961-05-16 102315#`, `#1961/05/16 102315#`, `#19610516 10:23:15#` e `#19610516T102315#`
- **THEN** ciascuno produce `DATETIME_CONST 19610516102315000`

#### Scenario: separatore T e senza secondi
- **WHEN** viene compilato `? #1961-05-16T10:23#`
- **THEN** produce `DATETIME_CONST 19610516102300000`

#### Scenario: parte non valida
- **WHEN** viene compilato `? #1961-02-30 10:00#` o `? #1961-05-16 25:00#`
- **THEN** il compilatore segnala `invalid date and time` e il codice di uscita non e' 0

### Requirement: Stampa di datetime e clocktime

Un `clocktime` SHALL stamparsi `HH:MM:SS` e un `datetime` `YYYY-MM-DD HH:MM:SS`, con lo spazio
come separatore e i secondi sempre presenti; `.mmm` SHALL seguire i secondi solo quando i
millisecondi non sono zero.

#### Scenario: stampa
- **WHEN** il programma esegue `? #100023#`, `? #19610516T1023#` e `? #10:00:23.250#`
- **THEN** stampa `10:00:23`, `1961-05-16 10:23:00` e `10:00:23.250`

### Requirement: Confronti fra datetime e clocktime

I sei confronti SHALL valere in ordine cronologico fra due `datetime` e fra due `clocktime`, e
fra una `date` e un `datetime` in entrambi gli ordini, con la data presa a mezzanotte. Un
`clocktime` confrontato con un altro tipo, o un `datetime` con un tipo diverso da `date` e
`datetime`, SHALL essere un errore runtime; gli operatori aritmetici restano errori.

#### Scenario: ordine
- **WHEN** il programma esegue `? (#10:00# < #10:00:00.001#)` e `? (#1961-05-16 10:00# > #1961-05-15 23:59#)`
- **THEN** stampa `true` e `true`

#### Scenario: data a mezzanotte
- **WHEN** il programma esegue `? (#2026-10-11# = #2026-10-11 00:00#)` e `? (#2026-10-11 00:00:00.001# > #2026-10-11#)`
- **THEN** stampa `true` e `true`

#### Scenario: clocktime con una data
- **WHEN** il programma esegue `? (#10:00# < #2026-10-11#)`
- **THEN** l'esecuzione fallisce con un errore runtime

#### Scenario: somma
- **WHEN** il programma esegue `? #10:00# + #10:00#`
- **THEN** l'esecuzione fallisce con un errore runtime

### Requirement: Confronti di datetime e clocktime con nil
Con `nil` a destra (vedi `comparison-operators`) `=` e `<>` SHALL valere `false` e `true`, e gli
altri confronti SHALL fallire con `the right operand of <op> is nil`.

#### Scenario: confronto con nil
- **WHEN** il programma esegue `? (#2026-10-11 10:00# = nil), " ", (#10:00# <> nil)` e poi `? (#10:00# < nil)`
- **THEN** stampa `false true` e poi l'esecuzione fallisce con `the right operand of < is nil`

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
