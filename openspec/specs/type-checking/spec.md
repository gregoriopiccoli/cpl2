# type-checking Specification

## Purpose

Enforce type compatibility for variable declarations and assignments. Every variable has associated type information, and assignments must be checked to ensure the assigned value's type is compatible with the variable's declared type.

## Requirements

### Requirement: Variables must have associated type information
The system SHALL associate each declared variable with its declared type. Type information MUST be stored and accessible for type checking purposes.

#### Scenario: Variable declared with type
- **WHEN** a variable is declared with a type (e.g., `var int i`)
- **THEN** the variable is registered with its declared type information

### Requirement: Type checking is governed by the CLI option
The type checks SHALL be disabled by default and SHALL be enabled only by the
interpreter's `--typecheck`/`-c` option (see `interpreter-cli`). When the option is
absent, an assignment whose value is incompatible with the variable's declared type
MUST NOT fail, MUST NOT produce any type error message, and MUST assign the value as
if the variable had no declared type. When the option is present, the checks behave as specified by
the other requirements of this specification.

#### Scenario: Incompatible assignment without the option
- **WHEN** the interpreter runs the program without `--typecheck`/`-c` and the program assigns a `str` value to a variable of type `int`
- **THEN** the assignment happens without any message, the program keeps running and prints whatever follows the assignment

#### Scenario: Incompatible assignment with the option
- **WHEN** the interpreter runs the program with `--typecheck`/`-c` and the program assigns a `str` value to a variable of type `int`
- **THEN** the type error message is printed and the program stops, as the checks behaved before this change

#### Scenario: Compatible assignments are unaffected by the switch
- **WHEN** a program only assigns compatible values, with and without `--typecheck`/`-c`
- **THEN** its execution and its output are identical in both cases

### Requirement: Promotion and marking do not depend on the option
Two adaptations SHALL happen with and without `--typecheck`/`-c`: an `int` assigned to a float-typed
name is promoted (see below), and an open array/dict assigned to a typed slot is marked (see
`typed-containers`).

#### Scenario: Promotion and marking without the option
- **WHEN** the interpreter runs without `--typecheck`/`-c` the program `var array[int] a := ["x"]`, `? a`, `? (a is array[int])`, `var float g := 1`, `? g`
- **THEN** the output is `[x]`, `true` and `1.0`: the array is marked and the int promoted, but nothing is rejected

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
compatibility SHALL respect nil/nullable semantics. A type declared as non-nil (e.g., `int!`, also
written `int not`) SHALL not accept `nil` values unless explicitly allowed by compatibility rules. Union
types (`|`) SHALL accept values compatible with any of the union members.

#### Scenario: Nil assignment to non-nil type
- **WHEN** a variable is declared as non-nil type (e.g., `var int not i`) and assigned `nil` while type checking is enabled
- **THEN** the assignment fails with a type error

#### Scenario: Union type assignment
- **WHEN** a variable is declared as a union type (e.g., `var int|str x`) and assigned a value compatible with one of the members while type checking is enabled
- **THEN** the assignment succeeds

### Requirement: A non-nil value is compatible when it belongs to the type
While type checking is enabled, a value other than `nil` SHALL be compatible with a declared type
exactly when it belongs to it according to `subtyping` (its type is a subtype of the declared type
and the `with` predicates hold): in particular a class accepts only its instances and those of the
classes that derive from it or declare conformance to it, and a proc/func type accepts only
procs/funcs whose signature is a subtype of it.

#### Scenario: Class-typed variable
- **WHEN** type checking is enabled, `class Px` is declared and the program executes `var Px x := 5`
- **THEN** the assignment fails with a type error naming `x` and the value `5`

#### Scenario: Nil in a class-typed variable
- **WHEN** type checking is enabled, `class Px` is declared and the program executes `var Px x := nil`
- **THEN** the assignment succeeds

#### Scenario: Function-typed variable with an incompatible function
- **WHEN** type checking is enabled, `proc p(int a)` is declared and the program executes `var (int: int) g := p`
- **THEN** the assignment fails with a type error

### Requirement: Il tipo date accetta solo valori date

Con `--typecheck`/`-c`, un nome dichiarato `date` (variabile, parametro o risultato di func) SHALL
accettare solo valori `date`, oltre a `nil` quando il tipo non e' `date!`. Ogni altro valore SHALL
essere rifiutato con il messaggio d'errore degli altri tipi, che nomina il valore e il tipo
`date`. Senza `--typecheck` il controllo non SHALL essere applicato.

#### Scenario: Assegnazione accettata

- **WHEN** con `--typecheck` viene eseguito `var date d := #20261011#` seguito da `d := #20261012#` e `? d`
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

- **WHEN** con `--typecheck` viene eseguito `var date not nd := #20261011#` seguito da `nd := nil`
- **THEN** l'assegnazione di `nil` fallisce come per ogni altro tipo `T!`

#### Scenario: Unione con date

- **WHEN** con `--typecheck` viene eseguito `var date|int u := 1` seguito da `u := #20261011#` e `? u`
- **THEN** entrambe le assegnazioni riescono e l'output e' `2026-10-11`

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

### Requirement: The int-to-float promotion does not depend on type checking
The promotion of an `int` assigned to a float-typed name SHALL happen whether or not type checking is enabled. With type checking enabled, an `int` assigned to a float-typed name SHALL NOT be reported as a type error.

#### Scenario: Promotion without type checking
- **WHEN** type checking is not enabled and the program `var float f := 0` followed by `? f` is executed
- **THEN** the output is `0.0`

#### Scenario: Promotion with type checking
- **WHEN** type checking is enabled and the program `var float f := 0` followed by `? f` is executed
- **THEN** the assignment succeeds without a type error and the output is `0.0`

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

### Requirement: I tipi dei parametri si risolvono nel contesto della dichiarazione
Il tipo di un parametro di func/proc/metodo SHALL essere cercato nel contesto in cui la
func/proc e' dichiarata (il modulo, o la classe per un metodo), come ogni altro nome, e non
solo tra i builtin: una classe o un'enum dichiarata prima SHALL poter essere il tipo di un
parametro. Un nome di tipo inesistente SHALL dare un errore a runtime riportato da `main`
(una riga su stderr, exit 1), senza terminazioni anomale.

#### Scenario: parametro con una classe come tipo
- **WHEN** il modulo dichiara `class Px` con `var int x := 1` e `proc p(Px o)` che stampa `o.x`, ed esegue `p(Px())`
- **THEN** stampa `1`

#### Scenario: parametro con un'enum come tipo
- **WHEN** il modulo dichiara `enum alfa a1,a2` e `proc p(alfa v)` che stampa `v`, ed esegue `p(alfa.a2)`
- **THEN** stampa `alfa.a2`

#### Scenario: tipo inesistente
- **WHEN** il modulo dichiara `proc p(Nessuno o)`
- **THEN** l'esecuzione fallisce con `Nessuno name not found` su stderr ed exit 1, senza segfault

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

### Requirement: Un risultato non assegnato si controlla alla fine della func
Con il check di tipo acceso, quando una func termina normalmente (in fondo al corpo, dopo i `post`)
con `result` ancora `nil`, il sistema SHALL controllare il risultato come per l'assegnazione
`result := nil`: se il tipo del risultato non accetta `nil` l'esecuzione SHALL fermarsi con l'errore
`result: value nil is not compatible with type <tipo>`, sulla riga dell'`end` della func (o dell'ultimo
`post` scritto in coda). Un tipo del risultato che accetta `nil` SHALL NOT dare errore.

#### Scenario: func int! che non assegna result
- **WHEN** il check di tipo e' acceso e `func int! f()` (corpo `? 1`, `end` alla riga 3 di `m`) viene chiamata
- **THEN** il programma stampa `1` e si ferma con `m:3: result: value nil is not compatible with type int!`

#### Scenario: assegnato su un solo ramo
- **WHEN** il check di tipo e' acceso e `func int! g(bool b)` assegna `result := 1` solo dentro `if b`
- **THEN** `g(true)` vale `1` e `g(false)` si ferma con `result: value nil is not compatible with type int!`

#### Scenario: un tipo che accetta nil
- **WHEN** il check di tipo e' acceso e `func int h()` non assegna `result`
- **THEN** `h()` vale `nil`, senza errori

#### Scenario: un metodo e una func generica
- **WHEN** il check di tipo e' acceso, un metodo `func C! m()` e un'istanziazione `id[int]` di `func [T] T! id(T x)` finiscono senza assegnare `result`
- **THEN** entrambe le chiamate si fermano con l'errore del risultato (`... with type <class m.C>!`, `... with type int!`)

### Requirement: Quando il risultato non si controlla
Una func uscita con un'eccezione SHALL NOT essere controllata alla fine. Senza il check di tipo la
fine di una func SHALL NOT controllare niente, come oggi.

#### Scenario: senza check di tipo
- **WHEN** il check di tipo e' spento e `func int! f()` non assegna `result`
- **THEN** `f()` vale `nil`, senza errori

#### Scenario: uscita per eccezione
- **WHEN** il check di tipo e' acceso e `func int! f()` esegue `raise("x")` dentro un `try` del chiamante
- **THEN** il `catch` riceve l'errore `x`, non quello del risultato

### Requirement: Il controllo del risultato non costa senza check di tipo
La fine di una func SHALL costare al massimo un test in piu' (il flag del check di tipo) quando il
check di tipo e' spento, e il controllo vero SHALL girare solo con il check acceso e `result` nil.

#### Scenario: misura
- **WHEN** si misura `fib(22)` con callgrind prima e dopo la change, senza `-c`
- **THEN** le istruzioni per chiamata crescono al massimo di un paio

### Requirement: Un'istanza con Call sta in un tipo firma

Un'istanza la cui classe ha `Call` SHALL appartenere a un tipo firma se la firma di `Call` gli appartiene, per il check di tipo, `is`, `switch type` e `catch`. Fra tipi dichiarati una classe non SHALL
essere un sottotipo di una firma.

#### Scenario: callback
- **WHEN** con `-c` si passa a `proc p((int: int) f)` un'istanza con `func int Call(int x)`
- **THEN** la chiamata e' accettata e `f(2)` esegue `Call`

#### Scenario: firma diversa
- **WHEN** `Call` ha un parametro `str`
- **THEN** `(i is (int: int))` e' `false` e con `-c` il passaggio e' un errore di tipo

### Requirement: Il tipo del risultato si verifica alla fine della func

Con `--typecheck`, alla fine del corpo di una func il valore di `result` SHALL appartenere al tipo dichiarato, qualunque esso sia; altrimenti SHALL esserci un errore di tipo sulla riga dell'`end`.
Senza `--typecheck` non SHALL esserci nessun controllo.

#### Scenario: oggetto chiuso dopo result
- **WHEN** `func File.Opened! apri()` esegue `result := f` e poi `f.Close()`, con `--typecheck`
- **THEN** la chiamata da' un errore su `result`

#### Scenario: tipo with su un oggetto
- **WHEN** `positivo` e' `C! with this.n > 0` e una func con quel risultato esegue `result := c` e poi `c.n := -5`, con `--typecheck`
- **THEN** la chiamata da' un errore su `result`

#### Scenario: valore ancora nel tipo
- **WHEN** l'oggetto cambia dopo `result := c` ma resta nel tipo dichiarato
- **THEN** la func ritorna senza errori

### Requirement: Il controllo all'assegnazione di result resta

Un valore che non sta nel tipo SHALL continuare a dare l'errore sulla riga di `result := ...`.

#### Scenario: valore sbagliato
- **WHEN** una func `int` esegue `result := "a"`, con `--typecheck`
- **THEN** l'errore e' sulla riga dell'assegnazione

### Requirement: Un nome che esclude nil non si legge prima di avere un valore

Con `--typecheck`/`-c`, leggere un nome (variabile, attributo, nome di un modulo, parametro `@`) il cui tipo dichiarato esclude `nil` e che vale ancora `nil` SHALL essere l'errore `<nome>: used before being assigned` sulla riga della lettura. Senza l'opzione il controllo SHALL NOT esserci.

#### Scenario: stampa prima dell'assegnazione
- **WHEN** un programma dichiara `var int! i` e poi esegue `? i`, con `-c`
- **THEN** si ferma con `i: used before being assigned` sulla riga di `? i`

#### Scenario: assegnata in tutti i rami
- **WHEN** `var int! i` e' seguita da un `if` che la assegna in ogni ramo e poi letta
- **THEN** non c'e' nessun errore

#### Scenario: senza -c
- **WHEN** lo stesso programma gira senza opzioni
- **THEN** `? i` stampa `nil`

### Requirement: Passare un riferimento non e' una lettura

Passare `@i` SHALL essere permesso anche se `i` non ha ancora un valore.

#### Scenario: parametro di uscita
- **WHEN** `var int! q` e' passata come `@q` a una proc che la assegna, e poi letta
- **THEN** non c'e' nessun errore

### Requirement: Gli attributi che escludono nil hanno un valore alla fine della costruzione

Con `--typecheck`/`-c`, finita la costruzione e prima degli invarianti, un attributo il cui tipo esclude `nil` e che vale `nil` SHALL dare l'errore `<Classe>: attribute <x> has no value` sulla riga della costruzione. Gli attributi dichiarati dentro un `with` di classe SHALL essere esclusi.

#### Scenario: Init che dimentica un attributo
- **WHEN** `class C` ha `var int! a` e un `Init` che non la assegna, e si esegue `C()` con `-c`
- **THEN** l'errore e' `C: attribute a has no value`

#### Scenario: attributo protetto da uno stato
- **WHEN** l'attributo `T!` senza valore e' dentro un `with` della classe
- **THEN** la costruzione riesce, e leggerlo prima di assegnarlo e' `a: used before being assigned`
