## ADDED Requirements

### Requirement: Il controllo di uno stato fuori dalla classe

Uno stato con nome di una classe, proprio o ereditato, SHALL poter essere controllato con `state o.Nome` e con `case Nome` in uno `switch state`, con lo stesso esito di `o.Nome`.

#### Scenario: stato ereditato
- **WHEN** `B` deriva da `A`, `A` dichiara lo stato `Pronto` e `b` e' un'istanza di `B` in quello stato
- **THEN** `state b.Pronto` non da' errore
