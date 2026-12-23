## MODIFIED Requirements

### Requirement: Le istanziazioni di una generica senza vincoli sono risolte
Una chiamata a un'istanziazione esplicita `f[T1, ...](...)` di una func generica del modulo SHALL
essere risolta come le altre, con gli argomenti di tipo al posto dei parametri di tipo, anche quando
la generica ha vincoli, purche' ogni obbligo `constraint T of f` sia certamente vero. Una chiamata
senza argomenti di tipo (inferenza) SHALL essere risolta allo stesso modo quando ogni parametro di
tipo e' dedotto con esattezza dagli argomenti. Una generica con parametri valore resta non risolta.

#### Scenario: istanziazione di una func generica senza vincoli
- **WHEN** `func [T] int uno(T x)` ha `post result = 1` e il modulo esegue `assert uno[int](3) = 1`
- **THEN** l'`assert` è `proved`

#### Scenario: istanziazione di una func generica con vincoli soddisfatti
- **WHEN** `class ordinabile`, `class numero(ordinabile)`, `func [T<ordinabile>] int conta(T x)` ha `post result = 1` e il modulo esegue `assert conta[numero](numero()) = 1`
- **THEN** l'`assert` è `proved`

#### Scenario: chiamata inferita risolta
- **WHEN** `func [T<ordinabile>] int conta(T x)` ha `post result = 1` e il modulo esegue `assert conta(numero()) = 1`
- **THEN** l'`assert` è `proved`

## ADDED Requirements

### Requirement: L'obbligo constraint di un'istanziazione scritta
Ogni istanziazione scritta di una func, proc o classe generica del modulo (`f[int]`, `q[dict[any]]`,
`pila[int]`, con uno o piu' argomenti) SHALL dare, per ogni parametro di tipo con vincoli, l'obbligo
`constraint T of f`: l'argomento sta in ogni vincolo, con le regole di sottotipo dell'interprete.
Deciso senza solver; un `refuted` SHALL essere seguito da `  error:` con il messaggio dell'interprete.

#### Scenario: un dict dove serve un array
- **WHEN** `type array[any] a_any`, `proc [T<a_any>] q(T x)` e una proc esegue `q[dict[any]]({})`
- **THEN** il rapporto contiene `constraint T of q refuted` seguito da `  error: proc m.q: dict[any] does not satisfy the constraint array[any] of T`

#### Scenario: una classe generica con un tipo base
- **WHEN** `class [T<ordinabile>] pila` e una proc esegue `var any p := pila[int]`
- **THEN** il rapporto contiene `constraint T of pila refuted` seguito da `  error: class m.pila: int does not satisfy the constraint m.ordinabile of T`

#### Scenario: una classe derivata soddisfa il vincolo
- **WHEN** `class numero(ordinabile)` e una proc esegue `var any p := pila[numero]`
- **THEN** con `--all` il rapporto contiene `constraint T of pila proved`

#### Scenario: un vincolo che non si decide
- **WHEN** il vincolo e' una classe di un altro modulo o un tipo che `verify` non modella
- **THEN** l'obbligo e' `not proved`

### Requirement: L'obbligo type arguments di un'istanziazione scritta
Un'istanziazione scritta di una generica del modulo con un numero di argomenti di tipo diverso da
quello dei parametri, o con un argomento che non e' un tipo, SHALL dare l'obbligo certo `type
arguments of f`, `refuted`, seguito da `  error:` con il messaggio dell'interprete; i vincoli non si
controllano allora.

#### Scenario: troppi argomenti di tipo
- **WHEN** una proc esegue `var any p := pila[numero, int]` con `pila` che ha un parametro di tipo
- **THEN** il rapporto contiene `type arguments of pila refuted` seguito da `  error: class m.pila takes 1 type arguments, got 2`

#### Scenario: un argomento che non e' un tipo
- **WHEN** una proc esegue `var any p := q[5]`
- **THEN** il rapporto contiene `type arguments of q refuted` seguito da `  error: proc m.q: 5 is not a type`

### Requirement: L'obbligo constraint di una chiamata inferita
La chiamata senza argomenti di tipo di una func o proc generica del modulo senza parametri valore
SHALL dare `constraint T of f` per ogni parametro di tipo con vincoli dedotto da un argomento il cui
parametro e' scritto `T` o `T!`: il tipo del valore (come lo deduce l'interprete) sta nei vincoli.
`proved`, `refuted` con controesempio, o `not proved` come `type of x`.

#### Scenario: il dict letterale di pf.cpl
- **WHEN** `type array[any] a_any`, `proc [T<a_any>] q(T x)` e una proc esegue `q({})`
- **THEN** il rapporto contiene `constraint T of q refuted`

#### Scenario: un array letterale o marcato
- **WHEN** una proc esegue `q([1, 2])`, oppure `q(a)` con `a` un parametro `array[int]`
- **THEN** con `--all` l'obbligo `constraint T of q` e' `proved`

#### Scenario: un tipo che dipende dal valore
- **WHEN** `proc r(int|array[int] v)` esegue `q(v)`
- **THEN** il rapporto contiene `constraint T of q refuted` con un controesempio in cui `v` e' un intero

#### Scenario: un argomento che puo' essere un intero
- **WHEN** `proc r(any v)` esegue `q(v)`
- **THEN** il rapporto contiene `constraint T of q refuted` con un controesempio in cui `v` e' un intero (l'interprete deduce `int`)

#### Scenario: un argomento di una classe base
- **WHEN** `func [T<numero>] int solo(T x)` e `proc r(ordinabile o)` esegue `solo(o)`
- **THEN** l'obbligo `constraint T of solo` e' `not proved` (`o` puo' essere un `numero` o no)

#### Scenario: nil non deduce niente
- **WHEN** una proc esegue `q(nil)`
- **THEN** nessun obbligo `constraint T of q` compare (l'interprete si ferma con `cannot infer T`, che resta fuori)
