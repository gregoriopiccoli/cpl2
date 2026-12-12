## MODIFIED Requirements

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
