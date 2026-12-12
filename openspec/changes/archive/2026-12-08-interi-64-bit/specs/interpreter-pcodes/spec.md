# Spec Delta

## MODIFIED Requirements

### Requirement: Overflow della divisione intera

`INT_MIN / -1` e `INT_MIN div -1` SHALL dare `INT_MIN` e `INT_MIN mod -1` SHALL dare `0`,
senza errore, come l'aritmetica intera a 64 bit con il giro (lo stesso del meno unario).

#### Scenario: INT_MIN diviso -1
- **WHEN** il programma esegue `var int m := -9223372036854775807 - 1` e poi `? m / -1`, `? m div -1` e `? m mod -1`
- **THEN** stampa `-9223372036854775808`, `-9223372036854775808` e `0`
