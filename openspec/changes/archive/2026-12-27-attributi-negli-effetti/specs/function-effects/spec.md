## MODIFIED Requirements

### Requirement: I nomi delle liste

Ogni nome semplice SHALL essere una variabile del modulo, anche dichiarata dopo o presa con `from`, o un modulo importato non nativo. Altrimenti il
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

## ADDED Requirements

### Requirement: Gli attributi nelle liste

Nella firma di un metodo le liste SHALL accettare `this.x`, un attributo dell'istanza proprio o ereditato, e `this`, tutti gli attributi. Fuori da un metodo
SHALL essere un errore di compilazione. In una classe senza basi un attributo che non esiste SHALL essere un errore di compilazione.

#### Scenario: variabili e attributi insieme
- **WHEN** un metodo di una classe con l'attributo `zzz` ha `reads xxx, yyy modifies xxx, this.zzz`
- **THEN** il sorgente si compila

#### Scenario: fuori da una classe
- **WHEN** una proc del modulo ha `modifies this.a`
- **THEN** il compilatore da' un errore

#### Scenario: un attributo che non c'e'
- **WHEN** una classe senza basi non ha `www` e un suo metodo ha `modifies this.www`
- **THEN** il compilatore da' un errore che nomina `www`
