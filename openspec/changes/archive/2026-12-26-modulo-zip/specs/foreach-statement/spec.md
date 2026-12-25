## MODIFIED Requirements

### Requirement: Solo collezioni iterabili

Una collezione che non è un array, un dizionario, una tupla, un'enum, un generatore o uno `zip.Zip` (per esempio `int`, `str`,
`bool`, `nil`) SHALL interrompere il programma con un errore a runtime prima della prima iterazione.

#### Scenario: Ciclo su un intero

- **WHEN** viene eseguito `for each i in 5`
- **THEN** il corpo non viene eseguito e il programma si interrompe con un messaggio d'errore

#### Scenario: Ciclo su una stringa

- **WHEN** viene eseguito `for each c in 'abc'`
- **THEN** il corpo non viene eseguito e il programma si interrompe con un messaggio d'errore
