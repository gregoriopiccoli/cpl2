## ADDED Requirements

### Requirement: Print nel codice tradotto

In un corpo `native auto` `v.Print()` SHALL dare lo stesso testo e gli stessi errori dell'interprete.

#### Scenario: un array
- **WHEN** una func `native auto` restituisce `a.Print()` con `a` uguale a `[1, 2]`
- **THEN** il risultato e' `[1,2]` con e senza la libreria
