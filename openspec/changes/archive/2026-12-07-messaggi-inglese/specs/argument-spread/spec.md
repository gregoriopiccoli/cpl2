# Spec Delta

## MODIFIED Requirements

### Requirement: Ribaltare altro e' un errore

`x!` su un valore che non e' un array, una tupla o un dict, `nil` compreso, SHALL fallire a
runtime sulla riga della chiamata con `spread: <value> is not an array, a tuple or a dict`, senza chiamare.

#### Scenario: intero
- **WHEN** il programma esegue `p(3!)`
- **THEN** l'esecuzione fallisce con `spread: 3 is not an array, a tuple or a dict`

#### Scenario: nil
- **WHEN** il programma esegue `var any n` e `p(n!)`
- **THEN** l'esecuzione fallisce con `spread: nil is not an array, a tuple or a dict`
