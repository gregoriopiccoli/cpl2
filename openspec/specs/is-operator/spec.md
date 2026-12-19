# is-operator Specification

## Purpose

Definisce la semantica dell'operatore `is` di cpl2, che risponde a runtime se il valore di
un'espressione appartiene a un tipo, con regole di appartenenza proprie e distinte da quelle del
check di tipo sulle assegnazioni.

## Requirements

### Requirement: Le due forme di is producono un booleano

Le espressioni `is(<expr>, <tipo>)` e `(<expr> is <tipo>)` SHALL essere equivalenti e SHALL valere
`true` se il valore di `<expr>` appartiene a `<tipo>`, `false` altrimenti. `<expr>` SHALL essere
valutata una sola volta. Il risultato SHALL essere un `bool` usabile ovunque serve un'espressione.

#### Scenario: Forma funzionale

- **WHEN** viene eseguito il programma `? is(1, int)`
- **THEN** l'output è `true`

#### Scenario: Forma infissa

- **WHEN** viene eseguito il programma `? ("alfa" is int)`
- **THEN** l'output è `false`

#### Scenario: Usato come condizione

- **WHEN** viene eseguito `var int i := 3` seguito da un `if (i is int)` che stampa `si` e un `else` che stampa `no`
- **THEN** l'output è `si`

### Requirement: Appartenenza ai tipi semplici

Un valore SHALL appartenere a `int`, `str`, `bool`, `float`, `date` solo se è rispettivamente un
intero, una stringa, un booleano, un float, una data. Nessuna conversione SHALL essere applicata.

#### Scenario: Tipo giusto e tipo sbagliato

- **WHEN** vengono eseguiti `? (1 is int)`, `? ("a" is str)`, `? (true is bool)`, `? (1 is str)`, `? ("1" is int)`, `? (true is int)`
- **THEN** l'output è, riga per riga, `true`, `true`, `true`, `false`, `false`, `false`

#### Scenario: Tipo float

- **WHEN** viene eseguito `? (1 is float)`
- **THEN** l'output è `false` e il programma non si ferma con `not impl!`

#### Scenario: Tipo date

- **WHEN** vengono eseguiti `? (#20261011# is date)`, `? (1 is date)` e `? (#20261011# is int)`
- **THEN** l'output è, riga per riga, `true`, `false`, `false`

### Requirement: nil appartiene solo ad any

Il valore `nil` SHALL appartenere solo a `any` (scritto anche `?`) e ai tipi unione che hanno `any`
fra le alternative; per ogni altro tipo `is` SHALL dare `false`. Un tipo `with` segue la regola del
suo tipo base: con base `any` anche `nil` passa al predicato (vedi "Tipo con with"). Questa regola SHALL valere solo per
`is`: il check di tipo sulle assegnazioni SHALL continuare ad accettare `nil` nei tipi senza `!`.

#### Scenario: nil e un tipo definito

- **WHEN** vengono eseguiti `? (nil is int)` e `? (nil is array[int])`
- **THEN** l'output è `false` per entrambi

#### Scenario: nil e any

- **WHEN** vengono eseguiti `? (nil is any)`, `? (nil is ?)` e `? (nil is int|?)`
- **THEN** l'output è `true` per tutti

#### Scenario: Una variabile int che vale nil

- **WHEN** viene eseguito `var int i := nil` e poi `? (i is int)`
- **THEN** la dichiarazione è accettata anche con il check di tipo acceso e l'output è `false`

### Requirement: any accetta qualunque valore

Ogni valore, `nil` compreso, SHALL appartenere a `any`/`?`.

#### Scenario: Valori diversi

- **WHEN** vengono eseguiti `? (1 is ?)`, `? ("a" is any)` e `? ([1] is ?)`
- **THEN** l'output è `true` per tutti

### Requirement: Tipo NOT

Un valore SHALL appartenere a `<tipo>!` (scritto anche `<tipo> not`) se non è `nil` e appartiene a `<tipo>`.

#### Scenario: NOT su un tipo semplice

- **WHEN** vengono eseguiti `? (1 is int not)`, `? (nil is int not)` e `? ("a" is int not)`
- **THEN** l'output è, riga per riga, `true`, `false`, `false`

#### Scenario: NOT su any

- **WHEN** vengono eseguiti `? (1 is ? not)` e `? (nil is ? not)`
- **THEN** l'output è `true` e poi `false`

### Requirement: Tipo unione

Un valore SHALL appartenere a un tipo unione `T1|...|Tn` se appartiene ad almeno una delle
alternative, con le regole di `is` applicate a ciascuna.

#### Scenario: Una delle alternative

- **WHEN** vengono eseguiti `? (1 is int|str)`, `? ("a" is int|str)` e `? (true is int|str)`
- **THEN** l'output è, riga per riga, `true`, `true`, `false`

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

### Requirement: Tuple verificate posizione per posizione

Un valore SHALL appartenere a `tuple[T1,...,Tn]` se è una tupla di esattamente n elementi e
l'elemento in posizione i appartiene a `Ti` secondo le regole di `is`, ricorsivamente.

#### Scenario: Tupla conforme

- **WHEN** viene eseguito `? (|1,"a",true| is tuple[int,str,bool])`
- **THEN** l'output è `true`

#### Scenario: Posizione sbagliata

- **WHEN** viene eseguito `? (|1,"a"| is tuple[str,int])`
- **THEN** l'output è `false`

#### Scenario: Arità diversa

- **WHEN** vengono eseguiti `? (|1,2| is tuple[int])` e `? (|1| is tuple[int,int])`
- **THEN** l'output è `false` per entrambi

#### Scenario: Non è una tupla

- **WHEN** viene eseguito `? ([1,2] is tuple[int,int])`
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
e ai tipi parametrici, le enum, le classi e i tipi proc/func. Una classe o func generica usata senza
argomenti di tipo SHALL fallire con `<genere> <modulo>.<nome> is generic: give its type arguments`.

#### Scenario: Nome usato come tipo che contiene un valore

- **WHEN** viene eseguito `var int mytype := 3` seguito da `? (1 is mytype)`
- **THEN** l'interprete termina con un errore a runtime e non stampa né `true` né `false`

#### Scenario: Una classe è un tipo

- **WHEN** sono dichiarate `class A` e `class D(A)` e vengono eseguiti `? (D() is A)`, `? (A() is D)` e `? (1 is A)`
- **THEN** l'output è `true`, `false`, `false`

#### Scenario: Una classe generica senza argomenti

- **WHEN** è dichiarata `class [T] mia` e viene eseguito `? (1 is mia)`
- **THEN** l'esecuzione fallisce con `class <modulo>.mia is generic: give its type arguments`

### Requirement: Un non tipo dentro un tipo composto
Dentro un tipo composto (alternativa di un'unione, elemento di `array`/`dict`/`tuple`) la parte che
non è un tipo SHALL dare l'errore solo quando la verifica la esamina: se il risultato è deciso prima,
o se non ci sono elementi da controllare, `is` dà il suo booleano senza errore.

#### Scenario: Un non tipo dentro un tipo composto

- **WHEN** viene eseguito `var int mytype := 3` seguito da `? (1 is int|mytype)`, `? ([] is array[mytype])` e `? ("a" is int|mytype)`
- **THEN** l'output è `true` e poi `true`, poi l'esecuzione fallisce con `is: 3 is not a type`

### Requirement: Tipo con with

Un valore SHALL appartenere a un tipo `<base> with <predicato>` se appartiene a `<base>` secondo
le regole di `is` e il predicato vale `true` con `this` legato al valore. Il predicato SHALL
essere valutato sempre, indipendentemente da `--typecheck`/`-c`, e SHALL NOT essere eseguito se
il valore non appartiene al tipo base. Un predicato che non restituisce un `bool` SHALL essere un
errore a runtime, non un `false`.

#### Scenario: Predicato vero
- **WHEN** il programma esegue `type int with this>0 positivo` e poi `? (5 is positivo)`
- **THEN** l'output e' `true`

#### Scenario: Predicato falso
- **WHEN** il programma esegue `type int with this>0 positivo` e poi `? (-1 is positivo)`
- **THEN** l'output e' `false`

#### Scenario: Tipo base non appartenente
- **WHEN** il programma esegue `type int with this>0 positivo` e poi `? ("a" is positivo)`
- **THEN** l'output e' `false` e il predicato non viene eseguito

#### Scenario: nil e tipo base
- **WHEN** il programma esegue `type int with true positivo` e poi `? (nil is positivo)`
- **THEN** l'output e' `false`, perche' `nil` non appartiene a `int` secondo le regole di `is`

#### Scenario: nil e un with con base any
- **WHEN** il programma esegue `type any with true w`, `type any with false w2` e poi `? (nil is w)` e `? (nil is w2)`
- **THEN** l'output e' `true` e poi `false`: `nil` appartiene ad `any` e decide il predicato

#### Scenario: Predicato non booleano
- **WHEN** il programma esegue `? is(5, int with 1)`
- **THEN** l'esecuzione fallisce con un errore a runtime che nomina `with` e `bool`

### Requirement: Le strutture cicliche si verificano senza ricorsione infinita

Un contenitore aperto che contiene se stesso, direttamente o indirettamente, SHALL essere
verificato da `is` senza ricorsione infinita: una coppia valore/tipo gia' in verifica SHALL
contare come appartenente.

#### Scenario: Array aperto che contiene se stesso

- **WHEN** viene eseguito `var any a := [1]`, `a[0] := a` e `? (a is array[array[?]|int])`
- **THEN** l'output è `true`
