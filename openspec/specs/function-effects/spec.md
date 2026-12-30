# function-effects Specification

## Purpose

Le clausole `reads` e `modifies` nella firma di func, proc e metodi: quali variabili del modulo, quali moduli importati e, nei metodi,
quali attributi dell'istanza la funzione legge e modifica. Il compilatore controlla i nomi delle liste, `verify` che il codice le rispetti.

## Requirements

### Requirement: Le clausole reads e modifies

Dopo i parametri di una func, una proc o un metodo, fra i modificatori e in qualunque ordine, SHALL potersi scrivere `reads <lista>` e `modifies <lista>`,
ciascuna una volta sola. La lista e' `nil`, `?` o uno o piu' nomi separati da virgole. Le clausole SHALL essere accettate anche con `abstract`, `...` e
`native`.

#### Scenario: due clausole
- **WHEN** la firma e' `proc registra(int n) modifies conti, totale reads listino`
- **THEN** il sorgente si compila

#### Scenario: clausola ripetuta
- **WHEN** la firma e' `proc p() reads a reads a`
- **THEN** l'errore e' `'reads' is repeated`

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

### Requirement: pure e le clausole

`pure` insieme a `reads` o `modifies` SHALL essere un errore di compilazione.

#### Scenario: pure con modifies
- **WHEN** la firma e' `proc q() pure modifies a`
- **THEN** l'errore e' `a pure proc cannot have 'reads' or 'modifies'`

### Requirement: Nessun effetto a runtime

Le clausole SHALL non cambiare l'esecuzione. I `.pcd` compilati prima SHALL continuare a girare senza cambio di versione del p-code.

#### Scenario: lista sbagliata
- **WHEN** `proc p() modifies nil` assegna una variabile del modulo e il programma si esegue, anche con `-c`
- **THEN** la variabile cambia e non c'e' nessun errore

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
