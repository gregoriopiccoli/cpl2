# Spec Delta

## MODIFIED Requirements

### Requirement: Un assert falso interrompe il programma

Quando la condizione vale `false`, l'esecuzione SHALL fallire con un errore a runtime riportato come
gli altri (`<modulo>:<riga>: <messaggio>` su stderr, codice d'uscita 1, riga dell'`assert`): il
messaggio SHALL essere `assert failed` nella forma senza messaggio, e `assert: <testo>` nella
forma `assert <condizione> : <messaggio>`, dove `<testo>` e' il valore del messaggio come lo
stamperebbe `?`.

#### Scenario: senza messaggio
- **WHEN** la riga 3 di `a.cpl` e' `assert 1>2`
- **THEN** l'esecuzione fallisce con `a:3: assert failed` e il codice d'uscita e' 1

#### Scenario: con messaggio
- **WHEN** la riga 4 di `a.cpl` e' `assert 0<=12<10 : "Out of bounds"`
- **THEN** l'esecuzione fallisce con `a:4: assert: Out of bounds`

#### Scenario: messaggio non stringa
- **WHEN** il programma esegue `assert false : 42`
- **THEN** l'esecuzione fallisce con `assert: 42`

#### Scenario: nel corpo di un metodo
- **WHEN** `Slice` esegue `assert 0<=idx<dim : "Out of bounds"` alla riga 12 di `v.cpl` e il programma legge `v[20]` su un vettore di dimensione 10
- **THEN** l'esecuzione fallisce con `v:12: assert: Out of bounds`

### Requirement: La condizione di un assert e' un bool

Una condizione che non vale `true` ne' `false` (compreso `nil`) SHALL far fallire l'esecuzione con
`assert: the condition is not a bool`.

#### Scenario: condizione intera
- **WHEN** il programma esegue `assert 1`
- **THEN** l'esecuzione fallisce con `assert: the condition is not a bool`
