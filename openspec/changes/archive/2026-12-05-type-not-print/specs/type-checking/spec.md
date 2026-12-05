## MODIFIED Requirements

### Requirement: Type compatibility follows the type system rules
While type checking is enabled via the interpreter's `--typecheck`/`-c` option, type
compatibility SHALL respect nil/nullable semantics. A type declared as non-nil (e.g., `int!`, also
written `int not`) SHALL not accept `nil` values unless explicitly allowed by compatibility rules. Union
types (`|`) SHALL accept values compatible with any of the union members.

#### Scenario: Nil assignment to non-nil type
- **WHEN** a variable is declared as non-nil type (e.g., `var int not i`) and assigned `nil` while type checking is enabled
- **THEN** the assignment fails with a type error

#### Scenario: Union type assignment
- **WHEN** a variable is declared as a union type (e.g., `var int|str x`) and assigned a value compatible with one of the members while type checking is enabled
- **THEN** the assignment succeeds

### Requirement: Il tipo date accetta solo valori date

Con `--typecheck`/`-c`, un nome dichiarato `date` (variabile, parametro o risultato di func) SHALL
accettare solo valori `date`, oltre a `nil` quando il tipo non e' `date!`. Ogni altro valore SHALL
essere rifiutato con il messaggio d'errore degli altri tipi, che nomina il valore e il tipo
`date`. Senza `--typecheck` il controllo non SHALL essere applicato.

#### Scenario: Assegnazione accettata

- **WHEN** con `--typecheck` viene eseguito `var date d := #20261011` seguito da `d := #20261012` e `? d`
- **THEN** l'assegnazione riesce e l'output e' `2026-10-12`

#### Scenario: Assegnazione rifiutata

- **WHEN** con `--typecheck` viene eseguito `var date d := 20261011`
- **THEN** l'esecuzione fallisce con un errore che nomina `20261011` e il tipo `date`

#### Scenario: Parametro date

- **WHEN** con `--typecheck` viene chiamata `proc p(date x)` con `p(1)`
- **THEN** la chiamata fallisce con l'errore di tipo per il valore `1` e il parametro `x`

#### Scenario: Risultato date

- **WHEN** con `--typecheck` una func dichiarata `func date f()` esegue `result := "2026-10-11"`
- **THEN** l'assegnazione a `result` fallisce con l'errore di tipo per il tipo `date`

#### Scenario: Tipo not date e nil

- **WHEN** con `--typecheck` viene eseguito `var date not nd := #20261011` seguito da `nd := nil`
- **THEN** l'assegnazione di `nil` fallisce come per ogni altro tipo `T!`

#### Scenario: Unione con date

- **WHEN** con `--typecheck` viene eseguito `var date|int u := 1` seguito da `u := #20261011` e `? u`
- **THEN** entrambe le assegnazioni riescono e l'output e' `2026-10-11`

### Requirement: An int assigned to a float-typed name is promoted to float
When an `int` value is assigned to a name whose declared type requires a float, the system SHALL store a float with the same numeric value instead of the int. A declared type requires a float when it is `float`, `float!`, or a union that has `float` among its alternatives and does not already accept the int as it is. The promotion SHALL apply to variable initialization and assignment, module names, proc/func parameters and a func's `result`.

#### Scenario: Initialization of a float variable with an int
- **WHEN** the program `var float f := 0` followed by `? f` and `? (f is float)` is executed
- **THEN** the output is `0.0` followed by `true`

#### Scenario: Assignment of an int to a float variable
- **WHEN** the program `var float f := 1.5` followed by `f := 3` and `? f / 2` is executed
- **THEN** the output is `1.5` (float division, not integer division)

#### Scenario: Mixed arithmetic keeps working after the promotion
- **WHEN** the program `var float f1 := 10.12`, `var float f2 := 0`, `? f1 + f2` is executed
- **THEN** the output is `10.12`

#### Scenario: Float parameter receiving an int argument
- **WHEN** a function declared `func float meta(float x)` with body `result := x / 2` is called as `meta(3)`
- **THEN** the call returns `1.5`

#### Scenario: Float result receiving an int
- **WHEN** a function declared `func float uno()` executes `result := 1` and `? uno()` is executed
- **THEN** the output is `1.0`

#### Scenario: Non-nil float type
- **WHEN** the program `var float not f := 2` followed by `? f` is executed
- **THEN** the output is `2.0`

#### Scenario: Union with float and without int
- **WHEN** the program `var float|str x := 1` followed by `? x` is executed
- **THEN** the output is `1.0`

#### Scenario: Union that already accepts the int
- **WHEN** the program `var int|float x := 1` followed by `? x` and `? (x is int)` is executed
- **THEN** the output is `1` followed by `true`

#### Scenario: Untyped and any variables keep the int
- **WHEN** the program `var ? v := 1` followed by `? v` is executed
- **THEN** the output is `1`

#### Scenario: Nil is not promoted
- **WHEN** the program `var float f := 1.0` followed by `f := nil` and `? f` is executed
- **THEN** the output is `nil`

### Requirement: La stampa di un tipo mostra any e dict

Stampando un tipo, nelle firme di proc, func e built-in e nei tipi composti, il tipo `any` (o
`?`) SHALL comparire come `any`, non come `nil`, e un tipo dizionario SHALL comparire come
`dict[<tipo>]`. Un tipo che rifiuta `nil` (scritto `T not` o `T!`) SHALL comparire come `T!`,
anche dentro tipi composti, firme e messaggi d'errore. I valori `nil` SHALL continuare a
stamparsi `nil`.

#### Scenario: parametro any di una proc
- **WHEN** il programma dichiara `proc p(any x, ? y)` e esegue `? p`
- **THEN** stampa `<proc <modulo>.p(any x, any y) -- pcode>`

#### Scenario: tipi composti
- **WHEN** il programma dichiara `type array[any] t`, `type tuple[int,any] u`, `type any|int w`, `type any not n` e li stampa
- **THEN** stampa `array[any]`, `tuple[int,any]`, `any|int` e `any!`

#### Scenario: tipo dict
- **WHEN** il programma dichiara `type dict[int] d` e esegue `? d`
- **THEN** stampa `dict[int]`

#### Scenario: tipo not stampato con il punto esclamativo
- **WHEN** il programma dichiara `type int not a`, `type array[str not] b`, `type tuple[int!,str] c` e li stampa
- **THEN** stampa `int!`, `array[str!]` e `tuple[int!,str]`

#### Scenario: parametro not di una proc
- **WHEN** il programma dichiara `proc p(int not x)` e esegue `? p`
- **THEN** stampa `<proc <modulo>.p(int! x) -- pcode>`

#### Scenario: messaggio del check di tipo
- **WHEN** con `--typecheck` il programma esegue `var int not i := nil`
- **THEN** il messaggio d'errore nomina il tipo come `int!`

#### Scenario: il valore nil
- **WHEN** il programma esegue `? nil`
- **THEN** stampa `nil`
