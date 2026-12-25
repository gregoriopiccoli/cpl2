# generic-inference Specification

## Purpose
Inferenza degli argomenti di tipo in cpl2: chiamare una func, proc o metodo generico senza argomenti
di tipo li deduce a runtime dai valori passati, poi la chiamata è quella esplicita.

## Requirements

### Requirement: Un template chiamato senza argomenti di tipo li inferisce
Chiamare una func, proc o metodo generico senza argomenti di tipo SHALL dedurre tutti i suoi
parametri di tipo dai valori degli argomenti e SHALL essere equivalente alla chiamata con gli argomenti
dedotti scritti: stessa istanziazione (in cache), stessi vincoli, stessa promozione e, con `-c`, stesso
controllo di tipo. Una chiamata con argomenti di tipo scritti SHALL restare invariata; argomenti di
tipo in parte scritti e in parte dedotti SHALL non esistere.

#### Scenario: func del modulo
- **WHEN** si esegue `func [T] T primo(array[T] a)`, `result := a[0]`, `end`, `? primo([7, 8]), " ", primo(["a"])`
- **THEN** stampa `7 a`

#### Scenario: la stessa istanziazione
- **WHEN** nel modulo `m` con la `primo` di sopra si esegue `? primo([7])`, poi `? primo[int]`
- **THEN** stampa `7` e poi `<func int m.primo[int](array[int] a) -- pcode>`

#### Scenario: metodo su un'istanza
- **WHEN** si esegue `class C`, `func [U] U m(U x)`, `result := x`, `end`, `end`, `? C().m("a")`
- **THEN** stampa `a`

#### Scenario: proc e parametri per nome
- **WHEN** si esegue `proc [T] p(T x, int k := 0)`, `? x, " ", T, " ", k`, `end`, `p(k := 2, x := 1.5)`
- **THEN** stampa `1.5 float 2`

#### Scenario: i vincoli valgono
- **WHEN** nel modulo `m` con `class ord`, `end`, `func [T<ord>] int f(T x)`, `result := 0`, `end` si esegue `? f(5)`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `func m.f: int does not satisfy the constraint m.ord of T`

### Requirement: Il tipo dato da un valore
Un argomento SHALL dare il suo tipo al parametro di tipo scritto come tipo del parametro: `int`,
`str`, la classe di un'istanza, l'enum di un valore di enum, il marchio di un array o dict marcato,
`array[any]`/`dict[any]` per uno aperto, per una tupla la tupla dei tipi dei suoi elementi. `nil`, un
contenitore vuoto e un parametro non passato SHALL non dare informazione.

#### Scenario: un array aperto legato direttamente
- **WHEN** si esegue `proc [T] nome(T x)`, `? T`, `end`, `nome([1, 2])`, `nome(5)`
- **THEN** stampa `array[any]` e poi `int`

#### Scenario: da una classe
- **WHEN** nel modulo `m` si esegue `class punto`, `end`, `proc [T] nome(T x)`, `? T`, `end`, `nome(punto())`
- **THEN** stampa `<class m.punto>`

### Requirement: Il confronto scende nella struttura del parametro
Dentro il tipo di un parametro l'inferenza SHALL scendere nella struttura: `array[T]` e `dict[T]`
prendono `T` dal marchio di un contenitore marcato o da ciascun elemento (valore, per un dict) di uno
aperto; `tuple[T, U]` da una tupla per posizione; `T!` come `T`. Unioni, firme e tipi `with` SHALL
non dare informazione.

#### Scenario: dagli elementi di un array aperto
- **WHEN** si esegue `func [T] T primo(array[T] a)`, `result := a[0]`, `end`, `var any v := primo([nil, 3])`, `? v`
- **THEN** stampa `nil`

#### Scenario: da un array marcato
- **WHEN** si esegue `proc [T] nome(array[T] a)`, `? T`, `end`, `var array[float] f := [1.5]`, `nome(f)`
- **THEN** stampa `float`

#### Scenario: da un dict e da una tupla
- **WHEN** si esegue `proc [K, V] due(dict[K] d, tuple[K, V] t)`, `? K, " ", V`, `end`, `due({"a": 1}, |2, "x"|)`
- **THEN** stampa `int str` (il tipo di un dict è quello dei valori)

### Requirement: L'inferenza da istanze, variadici e riferimenti
`C[T]` SHALL prendere `T` da un'istanza di `C[A]`, di una classe che ne deriva o di una che vi
dichiara la conformità (come per `-c`); un variadico `T a ...`/`T d*` da ciascun valore raccolto;
`T@ x` con `@v` dal tipo dichiarato di `v`.

#### Scenario: da un'istanza di una classe generica
- **WHEN** si esegue `class [T] pila`, `end`, `class pila_s(pila[str])`, `end`, `proc [T] elem(pila[T] p)`, `? T`, `end`, `elem(pila[int]())`, `elem(pila_s())`
- **THEN** stampa `int` e poi `str`

#### Scenario: da una classe conforme a un'istanziazione
- **WHEN** si esegue `class [T, int k] piccola`, `end`, `proc [T, int n] pp(piccola[T,n] a, piccola[T,n] b)`, `? "pp ", n`, `end`, `class conforme <piccola[int,3]>`, `var any T`, `var int k`, `end`, `var piccola[int,3] conf := conforme()`, `pp(conf, conf)`
- **THEN** stampa `pp 3` (prima: `cannot infer T of proc m.pp: give its type arguments`)

#### Scenario: variadico
- **WHEN** si esegue `func [T] int quanti(T a ...)`, `result := a.Len`, `end`, `? quanti(1, 2, 3)`
- **THEN** stampa `3`

#### Scenario: per riferimento
- **WHEN** si esegue `proc [T] azzera(T@ x)`, `x := nil`, `end`, `var int k := 3`, `azzera(@k)`, `? k`
- **THEN** stampa `nil`

### Requirement: I legami di un parametro devono coincidere
Se più argomenti danno informazione sullo stesso parametro di tipo, i tipi SHALL coincidere (stesso
tipo, anche attraverso un alias); `int` e `float` SHALL dare `float`. Ogni altro conflitto SHALL
essere l'errore a runtime `cannot infer <T> of <func|proc> <modulo>.<nome>: <tipo1> and <tipo2>`,
con i due tipi nell'ordine in cui sono stati trovati. Due classi diverse SHALL essere un conflitto
anche se una deriva dall'altra.

#### Scenario: int e float
- **WHEN** si esegue `func [T] T max(T a, T b)`, `if a > b`, `result := a`, `else`, `result := b`, `end`, `end`, `? max(1, 2.5), " ", max(3, 2.5)`
- **THEN** stampa `2.5 3.0`

#### Scenario: conflitto fra argomenti
- **WHEN** nel modulo `m` con la `max` di sopra si esegue `? max(1, "a")`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `cannot infer T of func m.max: int and str`

#### Scenario: conflitto negli elementi
- **WHEN** nel modulo `m` con `func [T] T primo(array[T] a)`, `result := a[0]`, `end` si esegue `? primo([1, "a"])`
- **THEN** su stderr `cannot infer T of func m.primo: int and str`

#### Scenario: classi derivate
- **WHEN** nel modulo `m` con `class A`, `end`, `class B(A)`, `end` e la `max` di sopra si esegue `? max(A(), B())`
- **THEN** su stderr `cannot infer T of func m.max: m.A and m.B`

### Requirement: Un parametro senza informazione è un errore
Se nessun argomento dà informazione su un parametro di tipo, la chiamata SHALL fallire con `cannot
infer <T> of <func|proc> <modulo>.<nome>: give its type arguments`, prima di istanziare.

#### Scenario: solo nel risultato
- **WHEN** nel modulo `m` con `func [T] T crea()`, `end` si esegue `? crea()`
- **THEN** su stderr `cannot infer T of func m.crea: give its type arguments`

#### Scenario: array vuoto
- **WHEN** nel modulo `m` con `func [T] T primo(array[T] a)`, `result := a[0]`, `end` si esegue `? primo([])`
- **THEN** su stderr `cannot infer T of func m.primo: give its type arguments`

#### Scenario: nil
- **WHEN** nel modulo `m` con `func [T] T id(T x)`, `result := x`, `end` si esegue `? id(nil)`
- **THEN** su stderr `cannot infer T of func m.id: give its type arguments`

### Requirement: Inferenza nei metodi
Le chiamate di un metodo generico senza argomenti di tipo SHALL inferire: su un'istanza (`o.m(x)`),
nel corpo (`m(x)`, la versione della classe dell'istanza), `inherited.m(x)` e la chiamata qualificata
`A.m(x)`, anche da un metodo non generico. I messaggi SHALL nominare il metodo qualificato dalla
classe.

#### Scenario: ricorsione senza argomenti
- **WHEN** si esegue `class C`, `func [U] int conta(array[U] a, int i)`, `if i >= a.Len`, `result := 0`, `else`, `result := 1 + conta(a, i + 1)`, `end`, `end`, `end`, `? C().conta([1, 2, 3], 0)`
- **THEN** stampa `3`

#### Scenario: inherited da un metodo normale
- **WHEN** si esegue `class A`, `func [U] str m(U x)`, `result := "A " + x`, `end`, `end`, `class B(A)`, `func str n()`, `result := inherited.m("y")`, `end`, `end`, `? B().n()`
- **THEN** stampa `A y`

#### Scenario: chiamata qualificata da un metodo normale
- **WHEN** si esegue `class A`, `func [U] str m(U x)`, `result := "A " + x`, `end`, `end`, `class B(A)`, `func str n()`, `result := A.m("w")`, `end`, `end`, `? B().n()`
- **THEN** stampa `A w`

#### Scenario: errore nominato dalla classe
- **WHEN** nel modulo `m` con `class C`, `func [U] U m(U x)`, `result := x`, `end`, `end` si esegue `? C().m(nil)`
- **THEN** su stderr `cannot infer U of func m.C.m: give its type arguments`

### Requirement: inherited in un metodo generico riusa gli argomenti di tipo
In un metodo generico istanziato `inherited(x)` SHALL riusare gli argomenti di tipo correnti, senza
inferire. Un metodo non generico non può chiamare con `inherited(x)` un metodo generico della base: la
ridefinizione è rifiutata (capability `generic-methods`).

#### Scenario: inherited con gli argomenti correnti
- **WHEN** si esegue `class A`, `func [U] str m(U x)`, `result := "A " + x`, `end`, `end`, `class B(A)`, `func [U] str m(U x)`, `result := "B " + inherited(x)`, `end`, `end`, `? B().m[str]("y")`
- **THEN** stampa `B A y`

### Requirement: Il costruttore di una classe generica non inferisce
Chiamare un template di classe senza argomenti di tipo SHALL restare l'errore `class <modulo>.<nome>
is generic: give its type arguments`.

#### Scenario: costruttore
- **WHEN** nel modulo `m` con `class [T] pila`, `end` si esegue `var any p := pila()`
- **THEN** su stderr `class m.pila is generic: give its type arguments`

### Requirement: Dedurre dal tipo di un generatore

Da un argomento generatore per un parametro `generator[T]` l'inferenza SHALL dedurre `T` dal tipo dei suoi elementi.

#### Scenario: primi n
- **WHEN** `func [T] T primi(generator[T] g, int n) generator` e' chiamata con `primi(pari(), 3)`
- **THEN** il risultato e' un `generator[int]`
