# Spec Delta

## MODIFIED Requirements

### Requirement: Overflow della divisione intera

`INT_MIN / -1` e `INT_MIN div -1` SHALL interrompere il programma con l'errore runtime
`integer overflow` (il quoziente `9223372036854775808` non sta in un `int`); `INT_MIN mod -1`
SHALL dare `0`, il resto matematico, senza errore.

#### Scenario: INT_MIN diviso -1
- **WHEN** il programma esegue `var int m := -9223372036854775807 - 1` e poi, ciascuno in un `try`, `? m / -1` e `? m div -1`, e infine `? m mod -1`
- **THEN** i due `catch` ricevono `integer overflow` e l'ultima istruzione stampa `0`
