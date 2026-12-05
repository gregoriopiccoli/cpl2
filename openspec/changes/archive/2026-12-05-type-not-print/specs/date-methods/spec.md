## MODIFIED Requirements

### Requirement: Spostare una data

`AddDays(int! days)` SHALL restituire la data spostata di `days` giorni (anche negativi).
`AddMonths(int! months)` e `AddYears(int! years)` SHALL spostare mese o anno; se il giorno
non esiste nel mese d'arrivo, il risultato SHALL essere l'ultimo giorno di quel mese. La data di
partenza SHALL restare invariata.

#### Scenario: giorni oltre la fine del mese
- **WHEN** il programma esegue `? #2026-12-30#.AddDays(3)`
- **THEN** stampa `2027-01-02`

#### Scenario: giorni negativi
- **WHEN** il programma esegue `? #2024-03-01#.AddDays(-1)`
- **THEN** stampa `2024-02-29`

#### Scenario: mese con giorno inesistente
- **WHEN** il programma esegue `? #2026-01-31#.AddMonths(1)`
- **THEN** stampa `2026-02-28`

#### Scenario: mesi negativi oltre l'anno
- **WHEN** il programma esegue `? #2026-03-15#.AddMonths(-14)`
- **THEN** stampa `2025-01-15`

#### Scenario: 29 febbraio più un anno
- **WHEN** il programma esegue `? #2024-02-29#.AddYears(1)`
- **THEN** stampa `2025-02-28`

#### Scenario: la data di partenza non cambia
- **WHEN** il programma esegue `var date d := #2026-10-11#`, `var date e := d.AddDays(1)` e `? d`
- **THEN** stampa `2026-10-11`

### Requirement: Distanza e mese

`DaysTo(date! other)` SHALL restituire il numero di giorni da questa data a `other`,
negativo se `other` viene prima. `StartOfMonth()` e `EndOfMonth()` SHALL restituire il primo e
l'ultimo giorno del mese della data.

#### Scenario: distanza in avanti
- **WHEN** il programma esegue `? #2026-02-01#.DaysTo(#2026-03-01#)`
- **THEN** stampa `28`

#### Scenario: distanza all'indietro
- **WHEN** il programma esegue `? #2026-12-25#.DaysTo(#2026-01-01#)`
- **THEN** stampa `-358`

#### Scenario: inizio e fine mese
- **WHEN** il programma esegue `? #2024-02-10#.StartOfMonth()` e `? #2024-02-10#.EndOfMonth()`
- **THEN** stampa `2024-02-01` e `2024-02-29`

### Requirement: Firme ed errori dei metodi di date

I metodi di `date` SHALL seguire il protocollo dei metodi built-in e stamparsi con la loro firma
(per esempio `<func date date.AddDays(int! days) -- built-in>`). Un nome che non è un metodo
SHALL fallire con `date: method '<nome>' not found`.

#### Scenario: stampa
- **WHEN** il programma esegue `? #2026-10-11#.DaysTo`
- **THEN** stampa `<func int date.DaysTo(date! other) -- built-in>`

#### Scenario: argomento non data
- **WHEN** il programma esegue `? #2026-10-11#.DaysTo(3)`
- **THEN** l'esecuzione fallisce con `DaysTo: other: il valore 3 non e' compatibile con il tipo date!`

#### Scenario: metodo inesistente
- **WHEN** il programma esegue `? #2026-10-11#.Hour()`
- **THEN** l'esecuzione fallisce con `date: method 'Hour' not found`
