## MODIFIED Requirements

### Requirement: Array verificati elemento per elemento

Un array **aperto** (vedi `typed-containers`) SHALL appartenere a `array[T]` se ogni suo elemento
appartiene a `T` secondo le regole di `is`, ricorsivamente; un array aperto vuoto SHALL
appartenere a `array[T]` per ogni `T`. Un array **marcato** `E` SHALL appartenere a `array[T]` se e
solo se `array[E]` e' sottotipo di `array[T]` (vedi `subtyping`), qualunque cosa contenga.

#### Scenario: Elementi omogenei e no

- **WHEN** vengono eseguiti `? ([1,2,3] is array[int])` e `? ([1,"a"] is array[int])`
- **THEN** l'output è `true` e poi `false`

#### Scenario: Elementi di tipo unione

- **WHEN** viene eseguito `? ([1,"a"] is array[int|str])`
- **THEN** l'output è `true`

#### Scenario: Array vuoto

- **WHEN** viene eseguito `? ([] is array[str])`
- **THEN** l'output è `true`

#### Scenario: Elemento nil

- **WHEN** vengono eseguiti `? ([1,nil] is array[int])` e `? ([1,nil] is array[?])`
- **THEN** l'output è `false` e poi `true`

#### Scenario: Array annidati

- **WHEN** vengono eseguiti `? ([[1],[2,3]] is array[array[int]])` e `? ([[1],["x"]] is array[array[int]])`
- **THEN** l'output è `true` e poi `false`

#### Scenario: Non è un array

- **WHEN** vengono eseguiti `? (1 is array[int])` e `? (|1,2| is array[int])`
- **THEN** l'output è `false` per entrambi

#### Scenario: Array marcato any che contiene solo int

- **WHEN** viene eseguito `var array[any] a := [1]` seguito da `? (a is array[int])` e `? (a is array[any])`
- **THEN** l'output è `false` e poi `true`

#### Scenario: Array marcato in un tipo piu' largo

- **WHEN** viene eseguito `var array[int] a := [1]` seguito da `? (a is array[int|str])`
- **THEN** l'output è `true`

### Requirement: Dizionari verificati valore per valore

Un dizionario **aperto** SHALL appartenere a `dict[T]` se ogni suo valore appartiene a `T`
secondo le regole di `is`, ricorsivamente; le chiavi non SHALL essere verificate e un dizionario
aperto vuoto SHALL appartenere a `dict[T]` per ogni `T`. Un dizionario **marcato** `E` SHALL
appartenere a `dict[T]` se e solo se `dict[E]` e' sottotipo di `dict[T]`.

#### Scenario: Valori omogenei e no

- **WHEN** vengono eseguiti `? ({"a":1,"b":2} is dict[int])` e `? ({"a":1,"b":"x"} is dict[int])`
- **THEN** l'output è `true` e poi `false`

#### Scenario: Dizionario vuoto e non dizionario

- **WHEN** vengono eseguiti `? ({} is dict[int])` e `? ([1] is dict[int])`
- **THEN** l'output è `true` e poi `false`

#### Scenario: Dizionario marcato

- **WHEN** viene eseguito `var dict[any] d := {"a":1}` seguito da `? (d is dict[int])`
- **THEN** l'output è `false`

### Requirement: Tipi proc e func

Un valore SHALL appartenere a un tipo proc o func se è una proc, una func, un metodo legato o un
built-in la cui firma è sottotipo del tipo secondo `subtyping` (arità e default, parametri
controvarianti, risultato covariante, nomi, func al posto di proc).

#### Scenario: Una func e un intero

- **WHEN** viene dichiarata `func int f(int x)` e vengono eseguiti `? (f is (int:int))` e `? (1 is (int:int))`
- **THEN** l'output è `true` e poi `false`

#### Scenario: Firma incompatibile

- **WHEN** viene dichiarata `func int f(int x)` e vengono eseguiti `? (f is (int:str))` e `? (f is (str:int))`
- **THEN** l'output è `false` per entrambi

### Requirement: Tipo non riconosciuto

Se l'operando di tipo di `is` non è un tipo, l'esecuzione SHALL fermarsi con un errore a runtime
invece di produrre un booleano. Sono tipi, oltre a quelli di base, alle unioni, ai `T!`, ai `with`
e ai tipi parametrici, le enum, le classi e i tipi proc/func.

#### Scenario: Nome usato come tipo che contiene un valore

- **WHEN** viene eseguito `var int mytype := 3` seguito da `? (1 is mytype)`
- **THEN** l'interprete termina con un errore a runtime e non stampa né `true` né `false`

#### Scenario: Una classe è un tipo

- **WHEN** sono dichiarate `class A` e `class D(A)` e vengono eseguiti `? (D() is A)`, `? (A() is D)` e `? (1 is A)`
- **THEN** l'output è `true`, `false`, `false`

## ADDED Requirements

### Requirement: Le strutture cicliche si verificano senza ricorsione infinita

Un contenitore aperto che contiene se stesso, direttamente o indirettamente, SHALL essere
verificato da `is` senza ricorsione infinita: una coppia valore/tipo gia' in verifica SHALL
contare come appartenente.

#### Scenario: Array aperto che contiene se stesso

- **WHEN** viene eseguito `var any a := [1]`, `a[0] := a` e `? (a is array[array[?]|int])`
- **THEN** l'output è `true`
