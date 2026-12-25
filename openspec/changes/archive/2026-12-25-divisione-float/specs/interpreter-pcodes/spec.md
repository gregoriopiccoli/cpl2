## ADDED Requirements

### Requirement: La barra fra interi da' un float
`a / b` SHALL compilarsi in `FDIV`, che fra due `int` da' il quoziente reale come `float`, anche quando e' intero, e con gli altri operandi si comporta come `DIV`.

#### Scenario: quoziente
- **WHEN** si esegue `? 7 / 2, " ", 6 / 2, " ", 7 div 2`
- **THEN** stampa `3.5 3.0 3`

#### Scenario: assegnato a un int
- **WHEN** si esegue con `-c` `var int x := 7 / 2`
- **THEN** e' l'errore `x: value 3.5 is not compatible with type int`

### Requirement: Il p-code di prima divide fra interi
Un `.pcd` compilato prima di questa change contiene `DIV`, che fra due `int` SHALL restare la divisione intera.

#### Scenario: file conservato
- **WHEN** si esegue un `.pcd` di prima con `? 7 / 2`
- **THEN** stampa `3`

## MODIFIED Requirements

### Requirement: Le operazioni fra interi non cambiano

Quando entrambi gli operandi sono interi, `PLUS`, `MINUS`, `MULT`, `DIV`, `MOD` e `IDIV` SHALL produrre un intero; `DIV` e' la divisione intera e si trova solo nel p-code di prima della change divisione-float.

#### Scenario: Divisione fra interi

- **WHEN** viene eseguito il programma `? 7 div 2` seguito da `? (7 div 2 is int)`
- **THEN** l'output è `3` seguito da `true`

#### Scenario: Somma fra interi

- **WHEN** viene eseguito il programma `? 1 + 2` seguito da `? (1 + 2 is float)`
- **THEN** l'output è `3` seguito da `false`

### Requirement: Divisione intera per zero

Quando entrambi gli operandi sono interi e il divisore e' `0`, `FDIV` (`/`), `DIV`, `IDIV` (`div`) e
`MOD` (`mod`) SHALL interrompere il programma con l'errore runtime `integer division by zero`,
riportato su stderr come `<modulo>:<riga>: integer division by zero` con codice di uscita 1.
Con un operando float la divisione SHALL restare quella IEEE.

#### Scenario: barra fra interi
- **WHEN** il programma `p` esegue `? 1` e alla riga 2 `? 1 / 0`
- **THEN** l'output e' `1`, su stderr compare `p:2: integer division by zero` e il codice di uscita e' 1

#### Scenario: div e mod
- **WHEN** il programma esegue `var int z := 0` e poi `? 7 div z`, oppure `? 7 mod z`
- **THEN** l'esecuzione fallisce con `integer division by zero`

#### Scenario: divisore float
- **WHEN** il programma esegue `? 1 / 0.0`
- **THEN** stampa `inf` senza errori

### Requirement: Overflow della divisione intera

`INT_MIN div -1` SHALL interrompere il programma con l'errore runtime
`integer overflow` (il quoziente `9223372036854775808` non sta in un `int`); `INT_MIN mod -1`
SHALL dare `0`, il resto matematico, senza errore, e `INT_MIN / -1` un `float`.

#### Scenario: INT_MIN diviso -1
- **WHEN** il programma esegue `var int m := -9223372036854775807 - 1` e poi `? m / -1`, `? m div -1` in un `try` e `? m mod -1`
- **THEN** la prima stampa `9223372036854775808.0`, il `catch` riceve `integer overflow` e l'ultima stampa `0`
