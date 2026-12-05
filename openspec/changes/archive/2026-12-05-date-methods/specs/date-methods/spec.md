## Purpose

Definisce i metodi del tipo `date`: la lettura delle parti di una data, il calcolo di date nuove
(giorni, mesi, anni, inizio e fine mese), la distanza in giorni e il letterale data come
ricevente.

## ADDED Requirements

### Requirement: Le parti di una data

`Year()`, `Month()` e `Day()` SHALL restituire anno, mese (1–12) e giorno (1–31) come `int`.
`DayOfWeek()` SHALL restituire il giorno della settimana ISO (1 = lunedì … 7 = domenica),
`DayOfYear()` il numero del giorno nell'anno (1–366), `IsLeapYear()` se l'anno è bisestile nel
calendario gregoriano e `DaysInMonth()` il numero di giorni del mese della data.

#### Scenario: anno, mese, giorno
- **WHEN** il programma esegue `? #2026-10-11#.Year()`, `? #2026-10-11#.Month()` e `? #2026-10-11#.Day()`
- **THEN** stampa `2026`, `10` e `11`

#### Scenario: giorno della settimana
- **WHEN** il programma esegue `? #2026-10-11#.DayOfWeek()` e `? #2000-01-01#.DayOfWeek()`
- **THEN** stampa `7` (domenica) e `6` (sabato)

#### Scenario: giorno dell'anno
- **WHEN** il programma esegue `? #2024-12-31#.DayOfYear()`
- **THEN** stampa `366`

#### Scenario: anno bisestile
- **WHEN** il programma esegue `? #2000-01-01#.IsLeapYear()` e `? #1900-01-01#.IsLeapYear()`
- **THEN** stampa `true` e `false`

#### Scenario: giorni del mese
- **WHEN** il programma esegue `? #2024-02-10#.DaysInMonth()` e `? #2026-04-10#.DaysInMonth()`
- **THEN** stampa `29` e `30`

### Requirement: Spostare una data

`AddDays(not int days)` SHALL restituire la data spostata di `days` giorni (anche negativi).
`AddMonths(not int months)` e `AddYears(not int years)` SHALL spostare mese o anno; se il giorno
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

`DaysTo(not date other)` SHALL restituire il numero di giorni da questa data a `other`,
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

### Requirement: Il risultato resta nell'intervallo dei letterali

Un metodo che produrrebbe una data con anno fuori da 0000–9999 SHALL fallire con
`<metodo>: data fuori dall'intervallo 0000-9999`.

#### Scenario: oltre l'ultimo giorno
- **WHEN** il programma esegue `? #9999-12-31#.AddDays(1)`
- **THEN** l'esecuzione fallisce con `AddDays: data fuori dall'intervallo 0000-9999`

#### Scenario: prima del primo giorno
- **WHEN** il programma esegue `? #0000-01-01#.AddMonths(-1)`
- **THEN** l'esecuzione fallisce con `AddMonths: data fuori dall'intervallo 0000-9999`

### Requirement: Firme ed errori dei metodi di date

I metodi di `date` SHALL seguire il protocollo dei metodi built-in e stamparsi con la loro firma
(per esempio `<func date date.AddDays(not int days) -- built-in>`). Un nome che non è un metodo
SHALL fallire con `date: method '<nome>' not found`.

#### Scenario: stampa
- **WHEN** il programma esegue `? #2026-10-11#.DaysTo`
- **THEN** stampa `<func int date.DaysTo(not date other) -- built-in>`

#### Scenario: argomento non data
- **WHEN** il programma esegue `? #2026-10-11#.DaysTo(3)`
- **THEN** l'esecuzione fallisce con `DaysTo: other: il valore 3 non e' compatibile con il tipo not date`

#### Scenario: metodo inesistente
- **WHEN** il programma esegue `? #2026-10-11#.Hour()`
- **THEN** l'esecuzione fallisce con `date: method 'Hour' not found`

### Requirement: Un letterale data come ricevente

Il compilatore SHALL accettare un letterale data come ricevente di `.Nome`, con la stessa
validazione di calendario del letterale da solo.

#### Scenario: letterale
- **WHEN** il programma esegue `? #2026/10/11#.Year()`
- **THEN** il sorgente compila senza errori e stampa `2026`

#### Scenario: letterale non valido
- **WHEN** il sorgente contiene `? #2026-02-30#.Year()`
- **THEN** il compilatore segnala `data non valida: #2026-02-30#` e termina con un codice d'uscita diverso da 0
