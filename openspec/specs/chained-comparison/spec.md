# chained-comparison Specification

## Purpose

Definisce il confronto concatenato a tre termini (`a<b<c` e le varianti con `<=`): il suo valore,
l'ordine di valutazione dei termini, i tipi ammessi e gli errori.

## Requirements

### Requirement: Il confronto concatenato vale la congiunzione dei due confronti

Le espressioni `a<b<c`, `a<=b<=c`, `a<b<=c` e `a<=b<c` SHALL valere `true` quando valgono sia il
confronto fra `a` e `b` sia quello fra `b` e `c`, ciascuno con il suo operatore, e `false`
altrimenti.

#### Scenario: dentro l'intervallo
- **WHEN** `idx` vale 3, `dim` vale 10 e il programma esegue `? 0<=idx<dim`
- **THEN** stampa `true`

#### Scenario: fuori dall'intervallo
- **WHEN** il programma esegue `? 0<=12<10` e `? 0<=-1<10`
- **THEN** stampa `false` due volte

#### Scenario: estremi
- **WHEN** il programma esegue `? 1<=1<=1`, `? 1<1<2`, `? 1<2<=2` e `? 1<=1<2`
- **THEN** stampa `true`, `false`, `true`, `true`

### Requirement: I termini si valutano una volta, da sinistra a destra

I tre termini SHALL essere valutati ciascuno una volta, nell'ordine in cui sono scritti, anche
quando il primo confronto e' gia' falso: il confronto concatenato non e' in corto circuito.

#### Scenario: termine centrale con effetti
- **WHEN** una func `f()` incrementa un contatore globale e restituisce 5, e il programma esegue `? 0<f()<10` e poi stampa il contatore
- **THEN** stampa `true` e poi `1`

#### Scenario: nessun corto circuito
- **WHEN** il programma esegue `? 5<1<g()` con `g()` che stampa `g`
- **THEN** stampa `g` e poi `false`

### Requirement: Il confronto concatenato segue le regole dei confronti singoli

Ciascuno dei due confronti SHALL comportarsi come lo stesso operatore scritto da solo: stessi tipi
ammessi (anche int e float misti, date e orari) e stessi errori a runtime per gli operandi che quel
confronto rifiuta.

#### Scenario: int e float
- **WHEN** il programma esegue `? 0<0.5<1`
- **THEN** stampa `true`

#### Scenario: date
- **WHEN** il programma esegue `? #2026-01-01#<=#2026-06-15#<#2027-01-01#`
- **THEN** stampa `true`

#### Scenario: operandi non confrontabili
- **WHEN** il programma esegue `? #2026-01-01#<1<2`
- **THEN** l'esecuzione fallisce con lo stesso errore di `? #2026-01-01#<1`
