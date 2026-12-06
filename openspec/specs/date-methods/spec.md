# date-methods Specification

## Purpose

Definisce i metodi del tipo `date`: la lettura delle parti di una data, il calcolo di date nuove
(giorni, mesi, anni, inizio e fine mese), la distanza in giorni e il letterale data come
ricevente.

## Requirements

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

### Requirement: Un letterale data come ricevente

Il compilatore SHALL accettare un letterale data come ricevente di `.Nome`, con la stessa
validazione di calendario del letterale da solo.

#### Scenario: letterale
- **WHEN** il programma esegue `? #2026/10/11#.Year()`
- **THEN** il sorgente compila senza errori e stampa `2026`

#### Scenario: letterale non valido
- **WHEN** il sorgente contiene `? #2026-02-30#.Year()`
- **THEN** il compilatore segnala `data non valida: #2026-02-30#` e termina con un codice d'uscita diverso da 0

### Requirement: Format sostituisce i token del pattern

`d.Format(pattern)` SHALL leggere il pattern da sinistra a destra e sostituire, a ogni
posizione, il token più lungo che vi comincia: `YYYY` (anno a 4 cifre), `YY` (ultime 2 cifre
dell'anno), `MMMM`/`MMM` (nome del mese intero/abbreviato), `MM`/`M` (mese con/senza zero),
`DD`/`D` (giorno con/senza zero), `dddd`/`ddd` (nome del giorno della settimana
intero/abbreviato).

#### Scenario: formato italiano numerico
- **WHEN** il programma esegue `? #2026-10-04#.Format("DD/MM/YYYY")`
- **THEN** stampa `04/10/2026`

#### Scenario: senza zeri
- **WHEN** il programma esegue `? #2026-03-03#.Format("D/M/YY")`
- **THEN** stampa `3/3/26`

#### Scenario: nomi
- **WHEN** il programma esegue `? #2026-10-04#.Format("dddd D MMMM YYYY")`
- **THEN** stampa `domenica 4 ottobre 2026`

#### Scenario: nomi abbreviati
- **WHEN** il programma esegue `? #2026-03-03#.Format("ddd D MMM")`
- **THEN** stampa `mar 3 mar`

#### Scenario: anno a due cifre con zero
- **WHEN** il programma esegue `? #0005-01-09#.Format("YY")`
- **THEN** stampa `05`

### Requirement: Il testo del pattern fuori dai token

Il testo fra `[` e `]` SHALL essere copiato senza le parentesi e senza interpretarlo; ogni altro
carattere che non inizia un token SHALL essere copiato così com'è, anche se non ASCII. Una
lettera maiuscola `D`, `M`, `Y` fuori dalle parentesi SHALL essere interpretata come token.

#### Scenario: testo letterale
- **WHEN** il programma esegue `? #2026-10-04#.Format("[Data:] DD.MM")`
- **THEN** stampa `Data: 04.10`

#### Scenario: lettere fuori dalle parentesi
- **WHEN** il programma esegue `? #2026-10-04#.Format("Data DD")`
- **THEN** stampa `4ata 04`, perché la `D` di `Data` è il token del giorno

#### Scenario: caratteri non ASCII
- **WHEN** il programma esegue `? #2026-10-04#.Format("D·MMM — YYYY")`
- **THEN** stampa `4·ott — 2026`

### Requirement: Format senza pattern scrive l'ISO

Il parametro `pattern` SHALL valere `"YYYY-MM-DD"` quando non è passato o vale `nil`, così che
`d.Format()` dia lo stesso testo della stampa della data.

#### Scenario: senza argomento
- **WHEN** il programma esegue `? #0005-01-09#.Format()` e `? #0005-01-09#.Format(nil)`
- **THEN** stampa `0005-01-09` due volte

#### Scenario: firma
- **WHEN** il programma esegue `? #2026-10-04#.Format`
- **THEN** stampa `<func str date.Format(str pattern:="YYYY-MM-DD") -- built-in>`

### Requirement: I nomi di Format sono italiani e minuscoli

I nomi dei mesi SHALL essere `gennaio febbraio marzo aprile maggio giugno luglio agosto settembre
ottobre novembre dicembre`, quelli dei giorni da lunedì `lunedì martedì mercoledì giovedì
venerdì sabato domenica`; le forme abbreviate SHALL essere le prime tre lettere (`gen`… `dic`,
`lun`… `dom`). Tutti in minuscolo e indipendenti dal locale del sistema.

#### Scenario: un giorno accentato
- **WHEN** il programma esegue `? #2026-10-07#.Format("dddd")`
- **THEN** stampa `mercoledì`

#### Scenario: tutti i mesi abbreviati
- **WHEN** il programma stampa `Format("MMM")` per il giorno 1 di ogni mese del 2026
- **THEN** stampa nell'ordine `gen feb mar apr mag giu lug ago set ott nov dic`

### Requirement: Una parentesi non chiusa è un errore

Una `[` nel pattern senza una `]` successiva SHALL far fallire l'esecuzione con
`Format: [ non chiusa nel pattern`. Una `]` senza `[` SHALL essere copiata come testo.

#### Scenario: parentesi aperta
- **WHEN** il programma esegue `? #2026-10-04#.Format("[giorno D")`
- **THEN** l'esecuzione fallisce con `Format: [ non chiusa nel pattern`

#### Scenario: parentesi chiusa da sola
- **WHEN** il programma esegue `? #2026-10-04#.Format("D]")`
- **THEN** stampa `4]`

### Requirement: WithTime da' un datetime

`d.WithTime(clocktime t)` di una `date` SHALL dare il `datetime` di quella data all'ora `t`;
senza argomento o con `nil` SHALL usare la mezzanotte. Un argomento che non e' un `clocktime`
SHALL essere un errore di tipo del built-in.

#### Scenario: con l'ora
- **WHEN** il programma esegue `? #2026-10-11#.WithTime(#10:30#)`
- **THEN** stampa `2026-10-11 10:30:00`

#### Scenario: mezzanotte
- **WHEN** il programma esegue `? #2026-10-11#.WithTime()` e `? (#2026-10-11#.WithTime() = #2026-10-11#)`
- **THEN** stampa `2026-10-11 00:00:00` e `true`
