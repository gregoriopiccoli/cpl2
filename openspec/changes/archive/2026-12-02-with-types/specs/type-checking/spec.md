# Spec Delta

## ADDED Requirements

### Requirement: Il predicato controlla prima il tipo base

Quando `--typecheck`/`-c` e' attivo, una verifica su un tipo con `with` SHALL controllare prima
il tipo base con le regole esistenti. Solo se il tipo base accetta il valore SHALL eseguire il
predicato con `this` legato al valore, e il valore SHALL essere accettato solo se il predicato
vale `true`. Se il tipo base rifiuta il valore, il predicato SHALL NOT essere eseguito.

#### Scenario: Assegnazione accettata
- **WHEN** con `--typecheck` il programma esegue `var int with this>0 x := 5`
- **THEN** l'assegnazione riesce

#### Scenario: Assegnazione rifiutata dal predicato
- **WHEN** con `--typecheck` il programma esegue `var int with this>0 x := -1`
- **THEN** l'assegnazione fallisce con un errore che nomina `x` e il tipo `int with(...)`

#### Scenario: Tipo base rifiutato
- **WHEN** con `--typecheck` il programma esegue `var int with this>0 x := "a"`
- **THEN** l'assegnazione fallisce per il tipo base e il predicato non viene eseguito

### Requirement: Il predicato si valuta in ogni forma di assegnazione

Con `--typecheck`/`-c` attivo, la verifica con predicato SHALL valere per l'assegnazione a una
variabile, l'inizializzazione alla dichiarazione, la legatura di un parametro e l'assegnazione a
`result`.

#### Scenario: Parametro con tipo con with
- **WHEN** con `--typecheck` una func ha un parametro di tipo `int with this>0` e viene chiamata
  con `-1`
- **THEN** la chiamata fallisce per il valore del parametro

#### Scenario: result con tipo con with
- **WHEN** con `--typecheck` una func dichiarata `func int with this>0 f()` esegue `result := -1`
- **THEN** l'assegnazione a `result` fallisce

#### Scenario: Variabile di modulo
- **WHEN** con `--typecheck` un nome di modulo dichiarato `int with this>0` riceve `-1`
- **THEN** l'assegnazione fallisce

### Requirement: Senza --typecheck il predicato non viene eseguito

Senza `--typecheck`/`-c` il tipo con `with` SHALL comportarsi come il solo tipo base, senza
eseguire il predicato (vedi la specifica `with-types`).

#### Scenario: Check spento
- **WHEN** il programma esegue `var int with this>0 x := -1` senza `--typecheck`/`-c`
- **THEN** l'assegnazione riesce e il predicato non viene eseguito

### Requirement: La promozione int-float guarda solo il tipo base

La decisione se un `int` assegnato a un nome debba diventare un `float` SHALL guardare solo il
tipo base di un tipo con `with`, senza eseguire il predicato. La promozione SHALL continuare a
funzionare come per il tipo base da solo, con e senza `--typecheck`/`-c`.

#### Scenario: Promozione con with
- **WHEN** il programma esegue `var float with this>0 f := 1` e poi `? f`
- **THEN** l'output e' `1.0`

#### Scenario: Il predicato non viene eseguito per decidere la promozione
- **WHEN** un tipo con `with` ha un predicato con un effetto collaterale e un `int` viene
  assegnato a una variabile di quel tipo che richiede un `float`
- **THEN** l'effetto collaterale avviene al piu' una volta, durante la verifica vera, e mai
  durante la decisione di promozione

## MODIFIED Requirements

### Requirement: Type compatibility follows the type system rules
While type checking is enabled via the interpreter's `--typecheck`/`-c` option, type
compatibility SHALL respect nil/nullable semantics. A type declared as non-nil (e.g., using
`NOT`) SHALL not accept `nil` values unless explicitly allowed by compatibility rules. Union
types (`|`) SHALL accept values compatible with any of the union members. A type with `with`
SHALL accept a value only if the value is compatible with its base type and its predicate
evaluates to `true` (see the requirement above).

#### Scenario: Nil assignment to non-nil type
- **WHEN** a variable is declared as non-nil type (e.g., `var int not i`) and assigned `nil` while type checking is enabled
- **THEN** the assignment fails with a type error

#### Scenario: Union type assignment
- **WHEN** a variable is declared as a union type (e.g., `var int|str x`) and assigned a value compatible with one of the union members while type checking is enabled
- **THEN** the assignment succeeds

#### Scenario: With type and base type
- **WHEN** a variable is declared with a `with` type and is assigned a value compatible with the base type and accepted by the predicate while type checking is enabled
- **THEN** the assignment succeeds
