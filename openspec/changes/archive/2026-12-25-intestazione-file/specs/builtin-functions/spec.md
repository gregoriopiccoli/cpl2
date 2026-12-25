## ADDED Requirements

### Requirement: Un built-in puo' avere parametri per riferimento

Un parametro di un built-in dichiarato per riferimento SHALL seguire le regole di quelli delle proc: si passa con `@nome`, il tipo dichiarato della variabile SHALL essere uguale a
quello del parametro, un valore senza `@` SHALL essere l'errore `parameter '<x>' is by reference: pass @name calling <built-in>`. La firma SHALL stamparlo `<tipo>@ <nome>`.

#### Scenario: firma
- **WHEN** il programma stampa `f.QueryHeader`
- **THEN** ottiene `<func bool File.QueryHeader(str@ header, int@ major, int@ minor) -- built-in>`

#### Scenario: tipo diverso
- **WHEN** `v` e' dichiarata `float` e il programma chiama `f.QueryHeader(major := @v)`
- **THEN** l'esecuzione fallisce con `parameter 'major' is int@, @v is float calling QueryHeader`
