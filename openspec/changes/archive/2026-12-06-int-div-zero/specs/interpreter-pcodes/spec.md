## ADDED Requirements

### Requirement: Divisione intera per zero

Quando entrambi gli operandi sono interi e il divisore e' `0`, `DIV` (`/`), `IDIV` (`div`) e
`MOD` (`mod`) SHALL interrompere il programma con l'errore runtime `divisione intera per zero`,
riportato su stderr come `<modulo>:<riga>: divisione intera per zero` con codice di uscita 1.
Con un operando float la divisione SHALL restare quella IEEE.

#### Scenario: barra fra interi
- **WHEN** il programma `p` esegue `? 1` e alla riga 2 `? 1 / 0`
- **THEN** l'output e' `1`, su stderr compare `p:2: divisione intera per zero` e il codice di uscita e' 1

#### Scenario: div e mod
- **WHEN** il programma esegue `var int z := 0` e poi `? 7 div z`, oppure `? 7 mod z`
- **THEN** l'esecuzione fallisce con `divisione intera per zero`

#### Scenario: divisore float
- **WHEN** il programma esegue `? 1 / 0.0`
- **THEN** stampa `inf` senza errori

### Requirement: Overflow della divisione intera

`INT_MIN / -1` e `INT_MIN div -1` SHALL dare `INT_MIN` e `INT_MIN mod -1` SHALL dare `0`,
senza errore, come l'aritmetica intera a 32 bit con il giro (lo stesso del meno unario).

#### Scenario: INT_MIN diviso -1
- **WHEN** il programma esegue `var int m := -2147483647 - 1` e poi `? m / -1`, `? m div -1` e `? m mod -1`
- **THEN** stampa `-2147483648`, `-2147483648` e `0`
