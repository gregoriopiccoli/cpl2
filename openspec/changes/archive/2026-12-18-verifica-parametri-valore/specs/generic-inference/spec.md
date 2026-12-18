# Spec Delta

## MODIFIED Requirements

### Requirement: Il confronto scende nella struttura del parametro
Dentro il tipo di un parametro l'inferenza SHALL scendere nella struttura: `array[T]` e `dict[T]`
prendono `T` dal marchio di un contenitore marcato o da ciascun elemento (valore, per un dict) di uno
aperto; `tuple[T, U]` da una tupla per posizione; `C[T]` da un'istanza di `C[A]`, di una classe che ne deriva o di una che vi dichiara la conformità
(come per `-c`);
`T!` come `T`; un variadico `T a ...`/`T d*` da ciascun valore raccolto; `T@ x` con `@v` dal tipo
dichiarato di `v`. Unioni, firme e tipi `with` SHALL non dare informazione.

#### Scenario: dagli elementi di un array aperto
- **WHEN** si esegue `func [T] T primo(array[T] a)`, `result := a[0]`, `end`, `var any v := primo([nil, 3])`, `? v`
- **THEN** stampa `nil`

#### Scenario: da un array marcato
- **WHEN** si esegue `proc [T] nome(array[T] a)`, `? T`, `end`, `var array[float] f := [1.5]`, `nome(f)`
- **THEN** stampa `float`

#### Scenario: da un dict e da una tupla
- **WHEN** si esegue `proc [K, V] due(dict[K] d, tuple[K, V] t)`, `? K, " ", V`, `end`, `due({"a": 1}, |2, "x"|)`
- **THEN** stampa `int str` (il tipo di un dict è quello dei valori)

#### Scenario: da un'istanza di una classe generica
- **WHEN** si esegue `class [T] pila`, `end`, `class pila_s(pila[str])`, `end`, `proc [T] elem(pila[T] p)`, `? T`, `end`, `elem(pila[int]())`, `elem(pila_s())`
- **THEN** stampa `int` e poi `str`

#### Scenario: variadico
- **WHEN** si esegue `func [T] int quanti(T a ...)`, `result := a.Len`, `end`, `? quanti(1, 2, 3)`
- **THEN** stampa `3`

#### Scenario: per riferimento
- **WHEN** si esegue `proc [T] azzera(T@ x)`, `x := nil`, `end`, `var int k := 3`, `azzera(@k)`, `? k`
- **THEN** stampa `nil`

#### Scenario: da una classe conforme a un'istanziazione
- **WHEN** si esegue `class [T, int k] piccola`, `end`, `proc [T, int n] pp(piccola[T,n] a, piccola[T,n] b)`, `? "pp ", n`, `end`, `class conforme <piccola[int,3]>`, `var any T`, `var int k`, `end`, `var piccola[int,3] conf := conforme()`, `pp(conf, conf)`
- **THEN** stampa `pp 3` (prima: `cannot infer T of proc m.pp: give its type arguments`)
