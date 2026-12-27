## ADDED Requirements

### Requirement: I post di un metodo promesso
I `post` di un metodo dichiarato `liskov` in una classe `not liskov` SHALL essere ereditati come quelli di una classe normale; quelli degli altri metodi della classe no.

#### Scenario: uno promesso e uno no
- **WHEN** `class A not liskov` ha `proc p() liskov` con `post n = 1` e `proc q()` con `post n = 2`, e `class B(A)` li ridefinisce tutti e due con `n := 0`
- **THEN** con `-c` `B().p()` fallisce con `m.B.p does not keep the post of m.A.p`, e `B().q()` riesce
