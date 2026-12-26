# assert-statement Specification

## Purpose

Definisce l'istruzione `assert`: una condizione controllata nel punto in cui e' scritta, che
interrompe il programma con un errore a runtime quando e' falsa.

## Requirements

### Requirement: Un assert vero non fa niente

`assert <condizione>` e `assert <condizione> : <messaggio>` SHALL proseguire senza effetti quando
la condizione vale `true`. Senza il controllo dei contratti (capability `runtime-checks`) SHALL NOT valutare
ne' la condizione ne' il messaggio.

#### Scenario: condizione vera
- **WHEN** il programma esegue `assert 1<2`, poi `assert 1<2 : "mai"` e poi `? "dopo"`
- **THEN** stampa solo `dopo` e il codice d'uscita e' 0

#### Scenario: dentro un metodo
- **WHEN** `Slice` di una classe esegue `assert 0<=idx<dim : "Out of bounds"` con `idx` valido
- **THEN** `Slice` restituisce il suo valore come se l'assert non ci fosse

### Requirement: Un assert falso interrompe il programma

Quando si controllano i contratti e la condizione vale `false`, l'esecuzione SHALL fallire con un errore a runtime riportato come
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

### Requirement: Le chiamate in un assert sono pure

Ogni chiamata scritta nella condizione o nel messaggio di un `assert` SHALL controllare a runtime,
prima di eseguire il chiamato, che sia puro (capability `pure-functions`); altrimenti SHALL essere
l'errore a runtime `<nome> is not pure` alla riga dell'`assert`, quando
l'`assert` si valuta.

#### Scenario: assert con una funzione pura
- **WHEN** si esegue `func int doppio(int n) pure`, `result := 2 * n`, `end`, `assert doppio(3) = 6`
- **THEN** l'esecuzione termina con codice 0

#### Scenario: assert con una funzione non pura
- **WHEN** si esegue il modulo `m` con `func int f()`, `result := 1`, `end` e alla riga 4 `assert f() = 1`
- **THEN** l'esecuzione termina con codice 1 e su stderr `m:4: f is not pure`
