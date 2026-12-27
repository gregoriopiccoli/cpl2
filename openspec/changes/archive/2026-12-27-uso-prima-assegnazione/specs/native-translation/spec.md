## ADDED Requirements

### Requirement: L'uso prima dell'assegnazione nel codice tradotto

Un corpo `native auto` che legge un nome il cui tipo esclude `nil` prima che abbia un valore SHALL dare lo stesso errore, sulla stessa riga, del corpo cpl2 eseguito con `--typecheck`.

#### Scenario: variabile non assegnata
- **WHEN** un corpo `native auto` dichiara `var int! i` e la legge prima di assegnarla
- **THEN** l'errore e' `i: used before being assigned`, con la libreria e senza
