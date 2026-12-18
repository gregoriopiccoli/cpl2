# Spec Delta

## MODIFIED Requirements

### Requirement: Obblighi di tipo
Ogni scrittura in uno slot dichiarato `int`, `int!`, `bool` o `bool!` (`VAR_STORE`, `STORE`,
`STORE_LOCAL`, `STORE_MODULE`, `STORE_RESULT`, e gli argomenti di una chiamata risolta) SHALL dare
un obbligo `type`: il valore appartiene al tipo con le regole di `--typecheck` (`nil` ammesso
senza `!`). Le scritture in slot di altri tipi non danno obblighi.

#### Scenario: nil in un int!
- **WHEN** si verifica `var int! y := nil`
- **THEN** l'obbligo `type` è `refuted`

#### Scenario: int in un bool
- **WHEN** si verifica `var bool b := 1`
- **THEN** l'obbligo `type` è `refuted`

#### Scenario: valore opaco
- **WHEN** si verifica `var str s := "a"` seguito da `var int n := s.At("a")`
- **THEN** l'obbligo `type` su `n` è `not proved`

## ADDED Requirements

### Requirement: I parametri variadici sono container
In un'unità, un parametro `T v ...` SHALL essere un array e un parametro `T d*` un dict, mai nil
all'ingresso. Il suo slot SHALL restare del tipo dichiarato senza `!` (`array[T]`, `dict[T]`), come
nell'interprete: assegnargli `nil` nel corpo non è un errore di tipo.

#### Scenario: variadico mai nil
- **WHEN** si verifica `proc p(int v ...)` con `var int! n := v.Len`
- **THEN** il rapporto non ha obblighi aperti su `n`

#### Scenario: nil assegnato al variadico
- **WHEN** si verifica `proc p(int v ...)` con `v := nil`
- **THEN** nessun obbligo è `refuted`

### Requirement: L'accessore Len
`x.Len` su un valore che `verify` sa essere una stringa, un array, un dict o una tupla SHALL essere
un `int` non nil e `>= 0`, senza gli effetti di una chiamata. Il valore SHALL contare come
approssimato: un obbligo che ne dipende non è mai `refuted` per il suo valore.

#### Scenario: lunghezza non negativa
- **WHEN** si verifica `proc p(int v ..., int d*)` con `assert v.Len >= 0` e `assert d.Len >= 0`
- **THEN** i due `assert` sono `proved`

#### Scenario: stringa vuota possibile
- **WHEN** si verifica `proc s(str t)` con `assert t.Len > 0`
- **THEN** l'`assert` è `not proved`

### Requirement: I parametri valore nei metodi delle classi generiche
In un metodo (o inizializzatore) di una classe generica, la lettura di un parametro valore della
classe il cui tipo dichiarato è `int`, `bool` o un tipo base (`str`, `date`, `datetime`,
`clocktime`) SHALL essere un ingresso dell'unità: un valore qualsiasi di quel tipo, mai nil, lo
stesso in ogni lettura dell'unità, e SHALL comparire nei controesempi con il suo nome. Un parametro
valore di un altro tipo (`with`, unione, enum) e il parametro valore di una func generica SHALL
restare opachi.

#### Scenario: dim nel corpo di Init
- **WHEN** si verifica `deptypes.cpl` (`class [T, int dim] vector`, `Init(T values ...)` con `if l>dim raise(...) end` e `for i:=0 to dim-1`, `Slice(int! idx)` e `Storeslice(int! idx, T value)` con `pre 0<=idx<dim`)
- **THEN** il rapporto è `verify: 5 proved, 0 refuted, 0 not proved`

#### Scenario: controesempio con il parametro valore
- **WHEN** si verifica `deptypes.cpl` con `func T Slice(int idx)` e `pre 0<=idx<dim`
- **THEN** l'obbligo `operand` del `pre` è `refuted` con il controesempio `idx = nil, dim = 0`

#### Scenario: un risultato int da dim
- **WHEN** si verifica un metodo `func int! Ultimo()` di `class [T, int dim] vector` con `pre dim > 0` e `result := dim - 1`
- **THEN** l'obbligo `overflow` è `proved`

### Requirement: L'inferenza dei parametri valore
Una chiamata inferita (senza argomenti di tipo) a una func o proc generica del modulo con un
parametro valore `n` scritto nei suoi parametri come argomento di una classe generica del modulo
(`vector[T,n]`) SHALL dare l'obbligo `infer n of <nome>`: i valori di `n` dedotti dalle istanze
passate sono uguali. Un argomento nil SHALL non dedurre niente; un argomento ignoto SHALL rendere
l'obbligo al più `not proved`.

#### Scenario: valori diversi
- **WHEN** si verifica `deptypes.cpl`, con `p(v1, v3)`, `v1 := vector[int,10]()` e `v3 := vector[int,20]()` variabili del modulo, `proc [T,int n] p(vector[T,n] a, vector[T,n] b)`
- **THEN** il rapporto contiene `deptypes:41: infer n of p refuted` e `verify` esce con 1

#### Scenario: valori uguali
- **WHEN** si verifica `p(v1, v2)` con `v1` e `v2` costruite con `vector[int,10]()`
- **THEN** il rapporto non elenca obblighi per quella riga

#### Scenario: istanza scritta da una funzione
- **WHEN** si verifica `p(v1, w)` dove `w` è una variabile del modulo assegnata anche in una proc chiamata prima
- **THEN** l'obbligo `infer n of p` è `not proved`

#### Scenario: argomento nil
- **WHEN** si verifica `p(v1, z)` con `var vector[int,20] z` senza valore
- **THEN** il rapporto non elenca obblighi per quella riga

### Requirement: Le variabili del modulo stabili
Nell'unità del modulo, una chiamata SHALL lasciare invariata una variabile del modulo che nessun
codice fuori dal codice di modulo può scrivere: nessuna scrittura per nome o `@x` nei corpi di func,
proc, classi e predicati `with`, nessuna scrittura `.x` con quel nome, e nessun `import` di un modulo
non nativo nel programma. Le altre variabili del modulo SHALL diventare arbitrarie come prima.

#### Scenario: una variabile che le chiamate non toccano
- **WHEN** si verifica `var int y := f(2)` (con `post result = n`), poi `assert f(3) = 3`, poi `begin y >= 0 >> y = 3` con `y := y + 1`
- **THEN** il `pre` e il `post` del blocco sono `proved`

### Requirement: Il tipo di uno slot dichiarato con un'istanziazione
Scrivere un'istanza costruita con `C[...]()`, con `C` una classe generica del modulo, in uno slot
dichiarato con un'istanziazione di una classe generica del modulo SHALL dare l'obbligo `type of
<nome>`: le due istanziazioni sono la stessa classe (stesso template, valori uguali, tipi uguali).
Un argomento di tipo che `verify` non sa confrontare SHALL rendere l'obbligo al più `not proved`.

#### Scenario: valore diverso
- **WHEN** si verifica `var vector[int,10] v := vector[int,20]()`
- **THEN** l'obbligo `type of v` è `refuted`

#### Scenario: tipo diverso
- **WHEN** si verifica `var vector[int!,10] n := vector[int,10]()`
- **THEN** l'obbligo `type of n` è `refuted`

#### Scenario: stessa istanziazione
- **WHEN** si verifica `var vector[A,10] c := vector[A,10]()` con `A` una classe del modulo
- **THEN** il rapporto non elenca obblighi per quella riga

#### Scenario: in una proc
- **WHEN** si verifica `var vector[int,10] e1 := vector[int,10]()` e `proc q()` con `e1 := vector[int,20]()`
- **THEN** l'obbligo `type of e1` nella proc è `refuted`

#### Scenario: argomento non confrontabile
- **WHEN** si verifica `var vector[numstr,10] u := vector[numstr,10]()` con `type int|str numstr`
- **THEN** l'obbligo `type of u` è `not proved`

### Requirement: Il tipo dichiarato di un'istanziazione vale per i valori
Un valore letto da uno slot dichiarato con un'istanziazione di una classe generica del modulo (una
variabile del modulo in una funzione o dopo una chiamata, un parametro) SHALL essere nil (salvo con
`!`) o un'istanza con quell'istanziazione, e così SHALL contare per `infer n of <nome>` e `type of
<nome>`. Due argomenti non nil SHALL dare valori uguali; se nessun argomento può dedurre `n`, la
chiamata SHALL essere un errore.

#### Scenario: variabili non nil lette in una proc
- **WHEN** si verifica una proc con `p(f1, f3)`, dove `f1 : vector[int,10]!` e `f3 : vector[int,20]!` sono variabili del modulo
- **THEN** l'obbligo `infer n of p` è `refuted`

#### Scenario: variabili annullabili lette in una proc
- **WHEN** si verifica una proc con `p(v1, v3)`, dove `v1 : vector[int,10]` e `v3 : vector[int,20]` sono variabili del modulo
- **THEN** l'obbligo `infer n of p` è `not proved` (con `v1` nil la chiamata deduce 20 e va)

#### Scenario: parametri
- **WHEN** si verifica `proc r(vector[int,10]! a, vector[int,20]! b)` con `p(a, b)`
- **THEN** l'obbligo `infer n of p` è `refuted`

#### Scenario: nessuno deduce
- **WHEN** si verifica `proc r(vector[int,10] a, vector[int,10] b)` con `p(a, b)`
- **THEN** l'obbligo `infer n of p` è `refuted` con il controesempio `a = nil, b = nil`

#### Scenario: nil in uno slot con !
- **WHEN** si verifica una proc con `f1 := nil`, dove `f1 : vector[int,10]!` è una variabile del modulo
- **THEN** l'obbligo `type of f1` è `refuted`

