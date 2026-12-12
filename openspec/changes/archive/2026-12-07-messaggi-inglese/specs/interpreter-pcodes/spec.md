# Spec Delta

## MODIFIED Requirements

### Requirement: Divisione intera per zero

Quando entrambi gli operandi sono interi e il divisore e' `0`, `DIV` (`/`), `IDIV` (`div`) e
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
