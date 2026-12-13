## MODIFIED Requirements

### Requirement: La condizione può chiamare funzioni e metodi

La condizione di un `with` in una classe SHALL poter chiamare funzioni del modulo, built-in e
metodi della classe, con le regole di una qualunque espressione di un metodo, purché siano
**puri**: ogni chiamata della condizione SHALL controllare a runtime, prima di eseguire il
chiamato, che sia puro (vedi la capability `pure-functions`), altrimenti SHALL essere l'errore a
runtime `<nome> is not pure`. La condizione stessa non è una funzione pura: legge i campi
dell'istanza e i nomi del modulo come prima.

#### Scenario: funzione del modulo nella condizione
- **WHEN** una classe ha `with valido(handle) Pronto`, con `valido` func pura del modulo che restituisce `handle > 0`, e un'istanza ha `handle = 3`
- **THEN** la compilazione riesce e `(c is C.Pronto)` è `true`

#### Scenario: metodo nella condizione
- **WHEN** una classe ha `with aperto() Opened`, con `aperto` func pura della classe
- **THEN** la compilazione riesce e lo stato vale quando `aperto()` dà `true`

#### Scenario: funzione non pura nella condizione
- **WHEN** una classe ha `with valido(handle) Pronto`, con `valido` func del modulo senza `pure`, e si valuta `(c is C.Pronto)`
- **THEN** è l'errore a runtime `valido is not pure`
