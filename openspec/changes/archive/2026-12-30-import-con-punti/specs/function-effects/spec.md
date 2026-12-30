## MODIFIED Requirements

### Requirement: I nomi delle liste

Ogni nome SHALL essere una variabile del modulo, anche dichiarata dopo o presa con `from`, o un modulo importato non nativo, scritto come nell'`import` (`geo.base`). Altrimenti il
compilatore SHALL dare l'errore `'x' is not a variable of this module nor an imported module`. Gli attributi si scrivono con `this`.

#### Scenario: costante
- **WHEN** `K` e' una costante del modulo e la firma e' `proc p() reads K`
- **THEN** l'errore e' `'K' is not a variable of this module nor an imported module`

#### Scenario: variabile dichiarata dopo
- **WHEN** `var int a := 0` viene dopo `proc p() reads a`
- **THEN** il sorgente si compila

#### Scenario: un attributo senza this
- **WHEN** `zzz` e' un attributo della classe, il modulo non ha `zzz`, e un metodo ha `modifies zzz`
- **THEN** l'errore e' `'zzz' is not a variable of this module nor an imported module`
