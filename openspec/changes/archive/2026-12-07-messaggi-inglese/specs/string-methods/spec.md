# Spec Delta

## MODIFIED Requirements

### Requirement: I metodi di str contano caratteri UTF-8

I metodi di `str` SHALL trattare la stringa come una sequenza di caratteri UTF-8: lunghezze,
posizioni e conteggi SHALL essere in caratteri, con indici da 0. Un ricevente o un argomento
stringa che non è UTF-8 valido SHALL far fallire la chiamata con `<metodo>: invalid UTF-8 string`.

#### Scenario: lunghezza con accenti
- **WHEN** il programma esegue `? "città".Len`
- **THEN** stampa `5`

#### Scenario: taglio su un carattere accentato
- **WHEN** il programma esegue `? "città".Left(5)`
- **THEN** stampa `città`

#### Scenario: UTF-8 non valido
- **WHEN** il ricevente contiene un byte che non forma un carattere UTF-8 valido e il programma ne legge `Len`
- **THEN** l'esecuzione fallisce con `Len: invalid UTF-8 string`

### Requirement: Left, Right e Substr estraggono una parte della stringa

`Left(int! count)` SHALL restituire i primi `count` caratteri, `Right(int! count)` gli
ultimi `count`, `Substr(int! start, int count)` i `count` caratteri da `start` (`count`
assente o `nil`: fino alla fine). Un `count` oltre la fine SHALL fermarsi alla fine, uno `start`
oltre la fine SHALL dare la stringa vuota; un `count` o uno `start` negativo SHALL fallire con
`<metodo>: <parametro> is negative`.

#### Scenario: Left
- **WHEN** il programma esegue `? "pippo".Left(3)`
- **THEN** stampa `pip`

#### Scenario: Right
- **WHEN** il programma esegue `? "pippo".Right(2)`
- **THEN** stampa `po`

#### Scenario: Substr
- **WHEN** il programma esegue `? "pippo".Substr(1,3)`
- **THEN** stampa `ipp`

#### Scenario: Substr fino alla fine
- **WHEN** il programma esegue `? "pippo".Substr(2)`
- **THEN** stampa `ppo`

#### Scenario: count oltre la fine
- **WHEN** il programma esegue `? "pippo".Left(10)`
- **THEN** stampa `pippo`

#### Scenario: start oltre la fine
- **WHEN** il programma esegue `? "pippo".Substr(9,2).Len`
- **THEN** stampa `0`

#### Scenario: count negativo
- **WHEN** il programma esegue `? "pippo".Left(-1)`
- **THEN** l'esecuzione fallisce con `Left: count is negative`

#### Scenario: start negativo
- **WHEN** il programma esegue `? "pippo".Substr(-1,2)`
- **THEN** l'esecuzione fallisce con `Substr: start is negative`

### Requirement: At e RAt come metodi

`s.At(str! find, int! occurrence:=1)` e `s.RAt(...)` SHALL dare lo stesso risultato delle
funzioni libere `At(find, s, occurrence)` e `RAt(find, s, occurrence)`, con gli stessi errori
per `find` vuota e `occurrence` minore di 1, il ricevente al posto di `source`.

#### Scenario: At con accenti
- **WHEN** il programma esegue `? "città casa".At("a")`
- **THEN** stampa `7`

#### Scenario: RAt
- **WHEN** il programma esegue `? "casa".RAt("a",2)`
- **THEN** stampa `1`

#### Scenario: find vuota
- **WHEN** il programma esegue `? "casa".At("")`
- **THEN** l'esecuzione fallisce con `At: find cannot be empty`
