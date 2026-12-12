## MODIFIED Requirements

### Requirement: Type compatibility follows the type system rules
While type checking is enabled via the interpreter's `--typecheck`/`-c` option, type
compatibility SHALL respect nil/nullable semantics. A type declared as non-nil (e.g., `int!`, also
written `int not`) SHALL not accept `nil` values unless explicitly allowed by compatibility rules. Union
types (`|`) SHALL accept values compatible with any of the union members. A value other than `nil`
SHALL be compatible with a declared type exactly when it belongs to it according to `subtyping`
(its type is a subtype of the declared type and the `with` predicates hold): in particular a class
accepts only its instances and those of the classes that derive from it or declare conformance to
it, and a proc/func type accepts only procs/funcs whose signature is a subtype of it.

#### Scenario: Nil assignment to non-nil type
- **WHEN** a variable is declared as non-nil type (e.g., `var int not i`) and assigned `nil` while type checking is enabled
- **THEN** the assignment fails with a type error

#### Scenario: Union type assignment
- **WHEN** a variable is declared as a union type (e.g., `var int|str x`) and assigned a value compatible with one of the members while type checking is enabled
- **THEN** the assignment succeeds

#### Scenario: Class-typed variable
- **WHEN** type checking is enabled, `class Px` is declared and the program executes `var Px x := 5`
- **THEN** the assignment fails with a type error naming `x` and the value `5`

#### Scenario: Nil in a class-typed variable
- **WHEN** type checking is enabled, `class Px` is declared and the program executes `var Px x := nil`
- **THEN** the assignment succeeds

#### Scenario: Function-typed variable with an incompatible function
- **WHEN** type checking is enabled, `proc p(int a)` is declared and the program executes `var (int: int) g := p`
- **THEN** the assignment fails with a type error

### Requirement: Only int is promoted, and only to float
The system SHALL NOT convert any other value on assignment: a float assigned to an `int` name, a `str` or `bool` assigned to a `float` name, and the elements of a tuple SHALL be stored unchanged, with type checking applying the existing compatibility rules to them. The elements of an array or dict follow the promotion rules of `typed-containers`: an int written into a container marked with a type that requires a float is promoted, nothing else is converted.

#### Scenario: Float assigned to an int variable
- **WHEN** type checking is enabled and the program `var int i := 1.5` is executed
- **THEN** the assignment fails with a type error reporting `i: il valore 1.5 non e' compatibile con il tipo int`

#### Scenario: String assigned to a float variable
- **WHEN** type checking is enabled and the program `var float f := "a"` is executed
- **THEN** the assignment fails with a type error reporting `f: il valore a non e' compatibile con il tipo float`

#### Scenario: Elements of a typed array are not promoted
- **WHEN** the program `var array[int] a := [1.5]` followed by `? a` is executed without type checking
- **THEN** the output is `[1.5]`: a float is never converted to an int

#### Scenario: Int elements of a float array become floats
- **WHEN** the program `var array[float] a := [1, 2]` followed by `? a` is executed
- **THEN** the output is `[1.0,2.0]`

#### Scenario: Elements of a tuple are not promoted
- **WHEN** the program `var tuple[float,float] t := |1, 2|` followed by `? t` is executed
- **THEN** the output is `|1,2|`
