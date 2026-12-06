# result-read Specification

## Purpose
La lettura di `result` nel corpo di una func: il risultato assegnato finora, usabile nelle
espressioni e nei `post`.

## Requirements

### Requirement: result si legge nel corpo di una func
`result` usato come valore nel corpo di una func o di un metodo func SHALL valere l'ultimo valore
assegnato con `result := ...` nella chiamata corrente (già adattato al tipo del risultato), oppure
`nil` se non è ancora stato assegnato. `result.metodo()`, `result[i]` e `result[i] := v` SHALL agire
su quel valore.

#### Scenario: accumulatore
- **WHEN** `func int somma(int n)` ha corpo `result := 0`, `var int i`, `for i:=1 to n` `result := result + i` `end`, e il programma esegue `? somma(4)`
- **THEN** stampa `10`

#### Scenario: non ancora assegnato
- **WHEN** `func any f()` stampa `result` prima di assegnarlo, e il programma chiama `f()`
- **THEN** stampa `nil`

#### Scenario: promozione già fatta
- **WHEN** `func float g()` esegue `result := 1` e poi `? result`
- **THEN** stampa `1.0`

### Requirement: result fuori da una func
`result` letto in una proc, a livello di modulo o nel corpo di una classe SHALL essere un errore a
runtime: `result: non e' dentro una func`.

#### Scenario: result in una proc
- **WHEN** `proc p()` esegue `? result` ed è chiamata
- **THEN** l'esecuzione fallisce con `result: non e' dentro una func`
