## ADDED Requirements

### Requirement: Del modulo term sono pure solo TextWidth e Fit

`term.TextWidth` e `term.Fit` SHALL essere pure. Le altre funzioni del modulo `term` SHALL non esserlo.

#### Scenario: calcolare una riga
- **WHEN** una func `pure` chiama `term.Fit("a", 3)`
- **THEN** da' il risultato senza errori

#### Scenario: leggere un tasto
- **WHEN** una func `pure` chiama `term.Key()`
- **THEN** l'errore a runtime e' `Key is not pure`
