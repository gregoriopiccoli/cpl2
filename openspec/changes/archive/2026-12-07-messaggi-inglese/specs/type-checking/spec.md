# Spec Delta

## MODIFIED Requirements

### Requirement: Assignment to a function result must be type-compatible
The system SHALL check type compatibility when a function assigns a value to its implicit `result` variable, using the function's declared return type and the same compatibility rules as variable assignment. If the value is not compatible, the assignment MUST fail with a type error naming `result`, and the program MUST stop as it does for any other rejected assignment.

#### Scenario: Compatible result assignment
- **WHEN** type checking is enabled and a function declared `func int f()` executes `result := 5`
- **THEN** the assignment succeeds and the call returns `5`

#### Scenario: Incompatible result assignment
- **WHEN** type checking is enabled and a function declared `func int f()` executes `result := "pippo"`
- **THEN** the assignment fails with a type error reporting `result: value pippo is not compatible with type int`, and the program stops

#### Scenario: Union return type
- **WHEN** type checking is enabled and a function declared `func int|str f()` assigns either an `int` or a `str` to `result`
- **THEN** the assignment succeeds

#### Scenario: Nil result in a non-nil return type
- **WHEN** type checking is enabled and a function whose return type is declared non-nil (e.g., `func int not f()`) executes `result := nil`
- **THEN** the assignment fails with a type error

#### Scenario: Nil result in a nullable return type
- **WHEN** type checking is enabled and a function declared `func int f()` executes `result := nil`
- **THEN** the assignment succeeds

#### Scenario: Any return type
- **WHEN** type checking is enabled and a function declared `func ? f()` assigns a value of any type to `result`
- **THEN** the assignment succeeds

#### Scenario: Type checking disabled
- **WHEN** type checking is not enabled and a function declared `func int f()` executes `result := "pippo"`
- **THEN** the assignment succeeds without any check, as for every other assignment

### Requirement: Only int is promoted, and only to float
The system SHALL NOT convert any other value on assignment: a float assigned to an `int` name, a `str` or `bool` assigned to a `float` name, and the elements of a tuple SHALL be stored unchanged, with type checking applying the existing compatibility rules to them. The elements of an array or dict follow the promotion rules of `typed-containers`: an int written into a container marked with a type that requires a float is promoted, nothing else is converted.

#### Scenario: Float assigned to an int variable
- **WHEN** type checking is enabled and the program `var int i := 1.5` is executed
- **THEN** the assignment fails with a type error reporting `i: value 1.5 is not compatible with type int`

#### Scenario: String assigned to a float variable
- **WHEN** type checking is enabled and the program `var float f := "a"` is executed
- **THEN** the assignment fails with a type error reporting `f: value a is not compatible with type float`

#### Scenario: Elements of a typed array are not promoted
- **WHEN** the program `var array[int] a := [1.5]` followed by `? a` is executed without type checking
- **THEN** the output is `[1.5]`: a float is never converted to an int

#### Scenario: Int elements of a float array become floats
- **WHEN** the program `var array[float] a := [1, 2]` followed by `? a` is executed
- **THEN** the output is `[1.0,2.0]`

#### Scenario: Elements of a tuple are not promoted
- **WHEN** the program `var tuple[float,float] t := |1, 2|` followed by `? t` is executed
- **THEN** the output is `|1,2|`

### Requirement: Il built-in typecheck legge e imposta il check di tipo

Il built-in `typecheck([on])` SHALL restituire il valore corrente del check di tipo. Con
l'argomento opzionale `on`, di tipo `bool`, SHALL impostare il flag al valore di `on` e
restituire il valore precedente; senza argomento, o con `on` uguale a `nil`, SHALL NOT cambiare
nulla. Lo stato iniziale è quello dell'opzione `--typecheck`/`-c`, e ogni modifica vale per le
assegnazioni successive, anche nei moduli importati.

#### Scenario: interrogazione a check spento
- **WHEN** il programma eseguito senza `--typecheck`/`-c` esegue `? typecheck()`
- **THEN** stampa `false` e il check resta spento

#### Scenario: interrogazione a check acceso
- **WHEN** il programma eseguito con `--typecheck`/`-c` esegue `? typecheck()`
- **THEN** stampa `true`

#### Scenario: accensione restituisce il valore precedente
- **WHEN** il programma eseguito senza `--typecheck`/`-c` esegue `? typecheck(true)` seguito da `? typecheck()`
- **THEN** stampa `false` e poi `true`

#### Scenario: spegnimento restituisce il valore precedente
- **WHEN** il programma eseguito con `--typecheck`/`-c` esegue `? typecheck(false)` seguito da `? typecheck()`
- **THEN** stampa `true` e poi `false`

#### Scenario: parametro per nome
- **WHEN** il programma eseguito senza `--typecheck`/`-c` esegue `? typecheck(on:=true)` seguito da `? typecheck()`
- **THEN** stampa `false` e poi `true`

#### Scenario: parametro assente non cambia lo stato
- **WHEN** il programma eseguito con `--typecheck`/`-c` esegue `? typecheck()` due volte
- **THEN** stampa `true` e poi `true`

#### Scenario: nil esplicito non cambia lo stato
- **WHEN** il programma eseguito con `--typecheck`/`-c` esegue `? typecheck(nil)` seguito da `? typecheck()`
- **THEN** stampa `true` e poi `true`

#### Scenario: il check spento dal built-in non rifiuta più
- **WHEN** il programma eseguito con `--typecheck`/`-c` esegue `typecheck(false)`, poi `var int i` e `i := "pippo"`, e infine `? i`
- **THEN** l'assegnazione riesce e stampa `pippo`

#### Scenario: il check acceso dal built-in rifiuta
- **WHEN** il programma eseguito senza `--typecheck`/`-c` esegue `typecheck(true)`, poi `var int i` e `i := "pippo"`
- **THEN** l'esecuzione fallisce con l'errore di tipo che nomina `i`, `pippo` e `int`

#### Scenario: argomento non bool
- **WHEN** il programma esegue `typecheck(1)`
- **THEN** l'esecuzione fallisce con `typecheck: on: value 1 is not compatible with type bool`
