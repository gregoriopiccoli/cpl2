# Spec Delta

## MODIFIED Requirements

### Requirement: Solo collezioni iterabili

Una collezione che non è un array, un dizionario, una tupla o un'enum (per esempio `int`, `str`,
`bool`, `nil`) SHALL interrompere il programma con un errore a runtime prima della prima iterazione.

#### Scenario: Ciclo su un intero

- **WHEN** viene eseguito `for each i in 5`
- **THEN** il corpo non viene eseguito e il programma si interrompe con un messaggio d'errore

#### Scenario: Ciclo su una stringa

- **WHEN** viene eseguito `for each c in 'abc'`
- **THEN** il corpo non viene eseguito e il programma si interrompe con un messaggio d'errore

## ADDED Requirements

### Requirement: Ciclo sui valori di un'enum
`for each v in e` con `e` enum SHALL assegnare a `v` i valori dell'enum in ordine di
dichiarazione; un'enum non ha chiave e la forma `for each v,k in e` SHALL interrompere il
programma con un errore a runtime prima della prima iterazione.

#### Scenario: Valori in ordine
- **WHEN** viene eseguito `for each v in alfa` con `enum alfa a1,a2` e il corpo stampa `v`
- **THEN** vengono stampati `alfa.a1` e `alfa.a2`

#### Scenario: Enum con chiave
- **WHEN** viene eseguito `for each v,k in alfa`
- **THEN** il corpo non viene eseguito e il programma si interrompe con un messaggio d'errore
