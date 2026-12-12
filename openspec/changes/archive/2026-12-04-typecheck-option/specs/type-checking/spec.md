# Spec Delta

## ADDED Requirements

### Requirement: Type checking is governed by the CLI option
The type checks SHALL be disabled by default and SHALL be enabled only by the
interpreter's `--typecheck`/`-c` option (see `interpreter-cli`). When the option is
absent, an assignment whose value is incompatible with the variable's declared type
MUST NOT fail, MUST NOT produce any type error message, and MUST assign the value as
if the variable had no declared type. When the option is present, the checks behave as
specified by the other requirements of this specification.

#### Scenario: Incompatible assignment without the option
- **WHEN** the interpreter runs the program without `--typecheck`/`-c` and the program assigns a `str` value to a variable of type `int`
- **THEN** the assignment happens without any message, the program keeps running and prints whatever follows the assignment

#### Scenario: Incompatible assignment with the option
- **WHEN** the interpreter runs the program with `--typecheck`/`-c` and the program assigns a `str` value to a variable of type `int`
- **THEN** the type error message is printed and the program stops, as the checks behaved before this change

#### Scenario: Compatible assignments are unaffected by the switch
- **WHEN** a program only assigns compatible values, with and without `--typecheck`/`-c`
- **THEN** its execution and its output are identical in both cases

## MODIFIED Requirements

### Requirement: Assignment to variables must be type-compatible
While type checking is enabled via the interpreter's `--typecheck`/`-c` option, the system
SHALL check type compatibility when assigning values to variables. If a value's type is not
compatible with the variable's declared type, the assignment MUST fail with an error.
When the option is absent, no such check happens (see the option-governed requirement above).

#### Scenario: Compatible assignment
- **WHEN** a variable of type `int` is assigned an `int` value while type checking is enabled
- **THEN** the assignment succeeds

#### Scenario: Incompatible assignment
- **WHEN** a variable of type `int` is assigned a value of incompatible type (e.g., `str`) while type checking is enabled
- **THEN** the assignment fails with a type error

### Requirement: Initialization at declaration must be type-compatible
While type checking is enabled via the interpreter's `--typecheck`/`-c` option, the system
SHALL check type compatibility when initializing a variable at declaration time. If the
initializer's type is not compatible with the declared type, the declaration/initialization
MUST fail with an error. When the option is absent, no such check happens.

#### Scenario: Compatible initialization
- **WHEN** a variable is declared and initialized with a compatible value (e.g., `var int i := 5`) while type checking is enabled
- **THEN** the initialization succeeds

#### Scenario: Incompatible initialization
- **WHEN** a variable is declared and initialized with an incompatible value while type checking is enabled
- **THEN** the initialization fails with a type error

### Requirement: Type compatibility follows the type system rules
While type checking is enabled via the interpreter's `--typecheck`/`-c` option, type
compatibility SHALL respect nil/nullable semantics. A type declared as non-nil (e.g., using
`NOT`) SHALL not accept `nil` values unless explicitly allowed by compatibility rules. Union
types (`|`) SHALL accept values compatible with any of the union members.

#### Scenario: Nil assignment to non-nil type
- **WHEN** a variable is declared as non-nil type (e.g., `var int not i`) and assigned `nil` while type checking is enabled
- **THEN** the assignment fails with a type error

#### Scenario: Union type assignment
- **WHEN** a variable is declared as a union type (e.g., `var int|str x`) and assigned a value compatible with one of the members while type checking is enabled
- **THEN** the assignment succeeds
