## ADDED Requirements

### Requirement: Gli attributi nelle liste riempite

Al posto di `reads ?` e `modifies ?` di un metodo `elaborate` SHALL scrivere anche gli attributi, come `this.x`, uno per uno.

#### Scenario: un metodo con un attributo
- **WHEN** `func int! add1(int! i) reads ? modifies ?` esegue `xxx := yyy` e `zzz := xxx`, con `zzz` attributo
- **THEN** la firma diventa `func int! add1(int! i) reads xxx, yyy modifies this.zzz, xxx`
