## ADDED Requirements

### Requirement: Attributi ristretti nei corpi tradotti
Un corpo tradotto che scrive un attributo SHALL controllare il tipo che l'attributo ha nella classe dell'oggetto, anche quando il corpo e' di una base e la classe lo restringe con `redef`.

#### Scenario: int ristretto a int!
- **WHEN** un metodo `native auto` di `A` esegue `x := v` con `var int x`, `A` e' `not liskov`, l'oggetto e' di `class B(A)` con `redef int! x`, e `v` e' `nil`
- **THEN** l'assegnazione fallisce con lo stesso messaggio dell'interprete con `-c`
