## ADDED Requirements

### Requirement: mod fra float in C++
In una func `native auto` `mod` con un operando `float` SHALL dare lo stesso valore dell'interprete.

#### Scenario: resto
- **WHEN** `func float! resto(float! a, float! b) native auto` esegue `result := a mod b` e si chiama `resto(-7.5, 2.0)`
- **THEN** il risultato e' `-1.5`, con e senza la libreria
