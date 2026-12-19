# subtyping Specification

## Purpose
Definisce il tipo di ogni valore e la relazione di sottotipo fra tipi (`S <= T`), su cui si
appoggiano il check di tipo delle assegnazioni (`--typecheck`/`-c`) e l'operatore `is`: tipi di
base, unioni, `T!`, `with`, enum, classi, tipi funzione e tipi parametrici con la loro varianza.

## Requirements

### Requirement: Ogni valore ha un tipo

Ogni valore SHALL avere un tipo: `int`, `str`, `bool`, `float`, `date`, `datetime`, `clocktime`
per i valori di base, l'enum per un valore di enum, la classe per un'istanza, la firma per una
proc/func, `array[E]`/`dict[E]` per un contenitore (vedi `typed-containers`), una tupla posizione
per posizione. Il tipo di un valore diverso da `nil` SHALL escludere `nil`.

#### Scenario: Tipo di un'istanza

- **WHEN** e' dichiarata `class A` con `end` e viene eseguito `? (A() is A)`
- **THEN** l'output e' `true`

#### Scenario: Tipo di un valore di base

- **WHEN** viene eseguito `? (1 is int)` e `? (1 is str)`
- **THEN** l'output e' `true` e poi `false`

### Requirement: Un valore sta in un tipo se il suo tipo ne e' sottotipo

Un valore diverso da `nil` SHALL stare in un tipo `T` se e solo se il suo tipo e' sottotipo di
`T` e, quando `T` ha predicati `with`, questi valgono sul valore. Il trattamento di `nil` resta
quello di ciascun uso: il check delle assegnazioni accetta `nil` nei tipi senza `!`, `is` lo
ammette solo in `any` (vedi `type-checking` e `is-operator`).

#### Scenario: Stessa regola per assegnazione e is

- **WHEN** con `--typecheck` sono dichiarate `class A` e `class D(A)` ed e' eseguito `var A x := D()` seguito da `? (x is A)`
- **THEN** l'assegnazione e' accettata e l'output e' `true`

### Requirement: Contenitori aperti e tuple si controllano elemento per elemento
I contenitori **aperti** (vedi `typed-containers`) e le tuple, che non hanno un tipo marcato, SHALL
essere controllati elemento per elemento (posizione per posizione per le tuple) contro il tipo degli
elementi di `T`, senza confrontare `array[any]`/`dict[any]` con `T`.

#### Scenario: Contenitore aperto controllato elemento per elemento

- **WHEN** con `--typecheck` vengono eseguiti `var any o := [1]`, `? (o is array[int])` e poi `var array[any] a := [1]`, `? (a is array[int])`
- **THEN** l'output e' `true` (l'array aperto ha solo int) e poi `false` (l'array marcato `any` non e' sottotipo)

### Requirement: Tipi di base

Un tipo di base SHALL essere sottotipo solo di se stesso, di `any` e delle unioni che lo
contengono. `int` non SHALL essere sottotipo di `float`: la promozione di un int in un nome
float (vedi `type-checking`) cambia il valore, non la relazione fra i tipi.

#### Scenario: int non e' sottotipo di float

- **WHEN** viene eseguito `? (1 is float)`
- **THEN** l'output e' `false`

#### Scenario: Un array di int non e' un array di float

- **WHEN** con `--typecheck` viene eseguito `var array[int] a := array[int](1)` seguito da `var array[float] b := a`
- **THEN** la seconda assegnazione fallisce con un errore di tipo

### Requirement: Unioni

`S` SHALL essere sottotipo dell'unione `A|B|...` se e' sottotipo di almeno una alternativa;
un'unione SHALL essere sottotipo di `T` se lo e' ognuna delle sue alternative.

#### Scenario: Un array di unione in uno slot piu' largo

- **WHEN** con `--typecheck` viene eseguito `var array[int|str] a := array[int|str](1, "x")` seguito da `var array[int|str|bool] b := a`
- **THEN** l'assegnazione e' accettata

#### Scenario: Un array di unione in uno slot piu' stretto

- **WHEN** con `--typecheck` viene eseguito `var array[int|str] a := array[int|str](1)` seguito da `var array[int] b := a`
- **THEN** la seconda assegnazione fallisce con un errore di tipo

#### Scenario: any in un'unione che contiene any

- **WHEN** con `--typecheck` vengono eseguiti `var array[any|int] a := array[any|int](1)`, `var array[int|any] b := a` e `var array[any] c := array[any](1)`, `var array[int|any] d := c`
- **THEN** tutte le assegnazioni sono accettate (`any` e' sottotipo di un'unione che contiene `any`)

### Requirement: Tipi che escludono nil

`T!` SHALL essere sottotipo di `T`. Un tipo `S` SHALL essere sottotipo di `U!` solo se esclude
`nil` ed e' sottotipo di `U`.

#### Scenario: Elementi non nil in uno slot che ammette nil

- **WHEN** con `--typecheck` viene eseguito `var array[int!] a := array[int!](1)` seguito da `var array[int] b := a`
- **THEN** l'assegnazione e' accettata

#### Scenario: Elementi che ammettono nil in uno slot che lo esclude

- **WHEN** con `--typecheck` viene eseguito `var array[int] a := array[int](1)` seguito da `var array[int!] b := a`
- **THEN** la seconda assegnazione fallisce con un errore di tipo

### Requirement: Tipi con with

`U with p` SHALL essere sottotipo di `U`. `U` non SHALL essere sottotipo di `U with p`. Due tipi
con predicato SHALL essere l'uno sottotipo dell'altro solo se sono lo stesso tipo dichiarato (lo
stesso nome `type`, o lo stesso alias): due predicati non si confrontano.

#### Scenario: Array di positivi in uno slot di int

- **WHEN** e' dichiarato `type int with this>0 positivo` e con `--typecheck` viene eseguito `var array[positivo] a := array[positivo](1)` seguito da `var array[int] b := a`
- **THEN** l'assegnazione e' accettata

#### Scenario: Array di int in uno slot di positivi

- **WHEN** e' dichiarato `type int with this>0 positivo` e con `--typecheck` viene eseguito `var array[int] a := array[int](1)` seguito da `var array[positivo] b := a`
- **THEN** la seconda assegnazione fallisce con un errore di tipo

### Requirement: Enum

Il tipo di un valore di enum SHALL essere la sua enum, sottotipo solo di se stessa, di `any` e
delle unioni che la contengono.

#### Scenario: Valori di due enum

- **WHEN** sono dichiarate `enum alfa a1,a2` e `enum beta b1` e vengono eseguiti `? (alfa.a1 is alfa)` e `? (beta.b1 is alfa)`
- **THEN** l'output e' `true` e poi `false`

### Requirement: Classi derivate

Una classe `D` dichiarata `class D(A)` SHALL essere sottotipo di `A` e, transitivamente, di ogni
classe da cui `A` deriva. Una classe non SHALL essere sottotipo delle proprie derivate.

#### Scenario: Istanza derivata in una variabile della base

- **WHEN** con `--typecheck` sono dichiarate `class A`, `class B(A)`, `class C(B)` ed e' eseguito `var A x := C()`
- **THEN** l'assegnazione e' accettata

#### Scenario: Istanza della base in una variabile derivata

- **WHEN** con `--typecheck` sono dichiarate `class A` e `class D(A)` ed e' eseguito `var D y := A()`
- **THEN** l'assegnazione fallisce con un errore di tipo

#### Scenario: Valore non istanza in una variabile di classe

- **WHEN** con `--typecheck` e' dichiarata `class Px` ed e' eseguito `var Px x := 5`
- **THEN** l'assegnazione fallisce con un errore di tipo

### Requirement: Conformita' dichiarata

Una classe `B` dichiarata `class B <A>` SHALL essere sottotipo di `A` anche senza derivarne, e
transitivamente delle classi da cui `A` deriva. Le derivate di `B` SHALL ereditarne la
conformita'. La conformita' e' nominale: una classe con gli stessi membri di `A` che non la
dichiara non SHALL esserne sottotipo.

#### Scenario: Conformita' senza ereditarieta'

- **WHEN** con `--typecheck` sono dichiarate `class Forma` e `class Quadrato <Forma>` ed e' eseguito `var Forma f := Quadrato()` seguito da `? (f is Forma)`
- **THEN** l'assegnazione e' accettata e l'output e' `true`

#### Scenario: Conformita' ereditata

- **WHEN** con `--typecheck` sono dichiarate `class Forma`, `class Quadrato <Forma>` e `class Q2(Quadrato)` ed e' eseguito `var Forma f := Q2()`
- **THEN** l'assegnazione e' accettata

#### Scenario: Stessa forma senza dichiarazione

- **WHEN** sono dichiarate `class Forma` con `var int x` e `class Altra` con `var int x` e viene eseguito `? (Altra() is Forma)`
- **THEN** l'output e' `false`

### Requirement: Firma di una proc o di una func

Il tipo di una proc o func SHALL essere la sua firma: genere (proc o func), per ogni parametro
nome, tipo e presenza di un default, e per una func il tipo del risultato. Hanno una firma anche
i metodi legati a un'istanza (senza il ricevente), i built-in e i metodi built-in legati a un
valore.

#### Scenario: Un metodo legato come valore

- **WHEN** e' dichiarata `class A` con `func int get(int k)` e con `--typecheck` viene eseguito `var (int: int) g := A().get`
- **THEN** l'assegnazione e' accettata

#### Scenario: Un built-in come valore

- **WHEN** con `--typecheck` viene eseguito `var (int: str!, str!) g := At`
- **THEN** l'assegnazione e' accettata (il terzo parametro di `At` ha un default)

#### Scenario: Un built-in con parametri che escludono nil

- **WHEN** con `--typecheck` viene eseguito `var (int: str, str) g := At`
- **THEN** l'assegnazione fallisce con un errore di tipo (`str` non e' sottotipo di `str!`, il parametro di `At`)

### Requirement: Arita' dei tipi funzione

Una funzione SHALL essere sottotipo di un tipo funzione con `n` parametri se ha almeno `n`
parametri e ogni parametro oltre l'`n`-esimo ha un default.

#### Scenario: Parametro in piu' con default

- **WHEN** e' dichiarata `func int f(int a, str b:="x")` e con `--typecheck` viene eseguito `var (int: int) g := f`
- **THEN** l'assegnazione e' accettata

#### Scenario: Parametro in piu' senza default

- **WHEN** e' dichiarata `func int f(int a, str b)` e con `--typecheck` viene eseguito `var (int: int) g := f`
- **THEN** l'assegnazione fallisce con un errore di tipo

#### Scenario: Parametri in meno

- **WHEN** e' dichiarata `func int f()` e con `--typecheck` viene eseguito `var (int: int) g := f`
- **THEN** l'assegnazione fallisce con un errore di tipo

### Requirement: Parametri controvarianti e risultato covariante

Per ogni posizione `i` del tipo funzione `T`, il tipo del parametro `i` di `T` SHALL essere
sottotipo del tipo del parametro `i` della funzione. Il tipo del risultato della funzione SHALL
essere sottotipo del tipo del risultato di `T`.

#### Scenario: Parametro piu' largo

- **WHEN** e' dichiarata `proc p(int|str a)` e con `--typecheck` viene eseguito `var (int) g := p`
- **THEN** l'assegnazione e' accettata

#### Scenario: Parametro piu' stretto

- **WHEN** e' dichiarato `type int with this>0 positivo`, la `proc p(positivo a)` e con `--typecheck` viene eseguito `var (int) g := p`
- **THEN** l'assegnazione fallisce con un errore di tipo

#### Scenario: Risultato piu' stretto

- **WHEN** e' dichiarata `func int f(int a)` e con `--typecheck` viene eseguito `var (any: int) g := f`
- **THEN** l'assegnazione e' accettata

#### Scenario: Risultato piu' largo

- **WHEN** e' dichiarata `func int|str f(int a)` e con `--typecheck` viene eseguito `var (int: int) g := f`
- **THEN** l'assegnazione fallisce con un errore di tipo

### Requirement: Func al posto di una proc

Una func SHALL essere sottotipo di un tipo proc con parametri compatibili: il risultato viene
ignorato. Una proc non SHALL essere sottotipo di un tipo func.

#### Scenario: Func dove serve una proc

- **WHEN** e' dichiarata `func int f(int a)` e con `--typecheck` viene eseguito `var (int) g := f`
- **THEN** l'assegnazione e' accettata

#### Scenario: Proc dove serve una func

- **WHEN** e' dichiarata `proc p(int a)` e con `--typecheck` viene eseguito `var (int: int) g := p`
- **THEN** l'assegnazione fallisce con un errore di tipo

### Requirement: Nomi dei parametri nei tipi funzione

Un tipo funzione SHALL poter dare un nome ai parametri (`(int: int x)`). Se il tipo da' un nome
al parametro in posizione `i`, la funzione SHALL avere in quella posizione un parametro con lo
stesso nome; le posizioni senza nome non pongono vincoli sul nome.

#### Scenario: Nome uguale

- **WHEN** e' dichiarata `func int f(int x)` e con `--typecheck` vengono eseguiti `var (int: int x) g := f` e `? g(x:=4)`
- **THEN** l'assegnazione e' accettata e l'output e' `4`

#### Scenario: Nome diverso

- **WHEN** e' dichiarata `func int f(int a)` e con `--typecheck` viene eseguito `var (int: int x) g := f`
- **THEN** l'assegnazione fallisce con un errore di tipo

#### Scenario: Tipo senza nomi

- **WHEN** e' dichiarata `func int f(int a)` e con `--typecheck` viene eseguito `var (int: int) g := f`
- **THEN** l'assegnazione e' accettata

### Requirement: Tipi parametrici covarianti

`array[E']` SHALL essere sottotipo di `array[E]` se `E'` e' sottotipo di `E`; lo stesso SHALL
valere per `dict`. Due scritture dello stesso tipo parametrico (`array[int]` in due punti, o un
alias e il tipo che nomina) SHALL essere lo stesso tipo.

#### Scenario: Covarianza

- **WHEN** con `--typecheck` viene eseguito `var array[int] a := array[int](1)` seguito da `var array[any] b := a`
- **THEN** l'assegnazione e' accettata

#### Scenario: Scritture diverse dello stesso tipo

- **WHEN** e' dichiarato `type array[int] ia` e con `--typecheck` viene eseguito `var ia a := array[int](1)` seguito da `var array[int] b := a`
- **THEN** entrambe le assegnazioni sono accettate

#### Scenario: Dict covarianti

- **WHEN** con `--typecheck` viene eseguito `var dict[int] d := dict[int]("a":1)` seguito da `var dict[any] e := d`
- **THEN** l'assegnazione e' accettata

### Requirement: Tuple covarianti per posizione

`tuple[A',B',...]` SHALL essere sottotipo di `tuple[A,B,...]` se hanno lo stesso numero di
posizioni e ogni posizione di sinistra e' sottotipo della corrispondente di destra.

#### Scenario: Tupla con elementi piu' stretti

- **WHEN** viene eseguito `? (|1,"a"| is tuple[int|str, any])`
- **THEN** l'output e' `true`

#### Scenario: Arita' diversa

- **WHEN** viene eseguito `? (|1,2,3| is tuple[int,int])`
- **THEN** l'output e' `false`
