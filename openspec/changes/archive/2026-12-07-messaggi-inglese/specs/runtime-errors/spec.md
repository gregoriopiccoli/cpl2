# Spec Delta

## MODIFIED Requirements

### Requirement: Una condizione non booleana
Una condizione di `if`, `elseif`, `while`, `until` o del `with` di un `for each` o di una comprensione
che non vale `true` o `false` SHALL essere l'errore `the condition is not a bool: <value>`, con il
valore stampato, qualunque sia il costrutto.

#### Scenario: while con un intero
- **WHEN** il programma esegue `while 1`
- **THEN** l'errore è `the condition is not a bool: 1`

#### Scenario: with di un for each con nil
- **WHEN** il programma esegue `for each v in [nil] with v`
- **THEN** l'errore è `the condition is not a bool: nil`
