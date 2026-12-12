# Spec Delta

## MODIFIED Requirements

### Requirement: Un parametro per referenza non è variabile di un ciclo
Un `for` o un `for each` (anche nelle comprehension) la cui variabile o chiave è un parametro per
referenza SHALL fallire a runtime all'inizio del ciclo con
`<x>: a reference parameter cannot be a loop variable`.

#### Scenario: for su un parametro per referenza
- **WHEN** `proc p(int@ x)` esegue `for x:=1 to 3` ... `end`
- **THEN** l'esecuzione fallisce con `x: a reference parameter cannot be a loop variable`
