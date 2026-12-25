## ADDED Requirements

### Requirement: Chiusura con while

Con `while <condizione>` nella testa la condizione SHALL essere valutata a ogni elemento dopo l'assegnazione di valore e chiave, prima del filtro `with` e del
corpo; se vale `false` il ciclo SHALL finire senza eseguire il corpo e senza prendere altri elementi. Una condizione non `bool` SHALL essere un errore a
runtime.

#### Scenario: chiusura al primo falso
- **WHEN** viene eseguito `for each int v in [1,2,9,3] while v < 5` con un corpo che stampa `v`
- **THEN** vengono stampati `1`, `2`

#### Scenario: condizione non booleana
- **WHEN** viene eseguito `for each int v in [1] while v`
- **THEN** il programma si interrompe con `the condition is not a bool: 1`

### Requirement: Chiusura con until

Con `until <condizione>` nella testa la condizione SHALL essere valutata dopo ogni esecuzione del corpo; se vale `true` il ciclo SHALL finire senza prendere
altri elementi. SHALL non essere valutata per un elemento saltato dal filtro. Un suo errore SHALL riportare la riga della testa.

#### Scenario: chiusura decisa dal corpo
- **WHEN** con `s` uguale a 0 viene eseguito `for each int v in [4,5,6,7] until s > 8` con un corpo che esegue `s := s + v`
- **THEN** alla fine `s` vale `9`

#### Scenario: elemento saltato
- **WHEN** viene eseguito `for each int v in [1,2,3] with v <> 2 until v = 2` con un corpo che stampa `v`
- **THEN** vengono stampati `1`, `3`

### Requirement: Le clausole della testa insieme

`with`, `while` e `until` SHALL potersi scrivere in qualunque ordine, ciascuna al massimo una volta, con lo stesso significato. Una clausola ripetuta SHALL
essere un errore di compilazione.

#### Scenario: with scritto prima di while
- **WHEN** viene eseguito `for each int v in [7,8,100,14] with v mod 7 = 0 while v < 100` con un corpo che stampa `v`
- **THEN** viene stampato solo `7`

#### Scenario: ripetizione
- **WHEN** la testa e' `for each int v in a while v < 5 while v > 0`
- **THEN** l'errore e' `'while' is repeated`

### Requirement: Nomi visibili nelle clausole di chiusura

`while` e `until` SHALL vedere le variabili del ciclo e i nomi visibili fuori dal ciclo, non le variabili dichiarate nel corpo.

#### Scenario: variabile del corpo
- **WHEN** la testa e' `for each int v in [1] until k = 1` e `k` e' dichiarata solo nel corpo
- **THEN** a runtime l'errore e' `k name not found`

### Requirement: Variabili dopo una chiusura anticipata

Una variabile del ciclo dichiarata fuori SHALL contenere, dopo il ciclo, l'elemento che ha reso falso il `while` o l'ultimo elaborato prima della chiusura
con `until`.

#### Scenario: while
- **WHEN** con `var int v` viene eseguito `for each v in [1,2,9,3] while v < 5` e poi `? v`
- **THEN** viene stampato `9`
