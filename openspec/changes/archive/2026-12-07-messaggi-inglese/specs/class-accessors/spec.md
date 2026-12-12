# Spec Delta

## MODIFIED Requirements

### Requirement: o.X := v scrive tramite set_X

Quando un'istanza non ha un membro `X` e la sua classe ha, proprio o ereditato, un metodo
`set_X`, l'assegnamento qualificato `o.X := v` (anche `this.X := v`) SHALL chiamare `set_X(v)`
sull'istanza. Il valore dell'espressione di assegnamento SHALL restare `v`. Il valore passato SHALL
seguire le regole del parametro di `set_X`: promozione int -> float e, con `--typecheck`, il check.

#### Scenario: setter
- **WHEN** `class C` dichiara `var int v` e `proc set_x(int n)` con `v := n+1`, `get_x` che restituisce `v`, e il programma esegue `var C c := C()`, `c.x := 4` e `? c.x`
- **THEN** stampa `5`

#### Scenario: promozione
- **WHEN** `set_f` ha il parametro `float g` e il programma esegue `c.f := 2`
- **THEN** `set_f` riceve `2.0`

#### Scenario: tipo rifiutato
- **WHEN** con `--typecheck` `set_x` ha il parametro `int n` e il programma esegue `c.x := "a"`
- **THEN** l'esecuzione fallisce con `n: value a is not compatible with type int`

### Requirement: Accessore in sola lettura o in sola scrittura

Con `get_X` e senza `set_X`, `o.X := v` SHALL fallire con `class <C>: X is read-only`; con
`set_X` e senza `get_X`, la lettura `o.X` SHALL fallire con `class <C>: X is write-only`.
`<C>` e' la classe dell'istanza, qualificata con il modulo. Un nome che non e' ne' membro ne'
accessore SHALL dare l'errore di oggi.

#### Scenario: sola lettura
- **WHEN** la classe `C` di `m.cpl` ha solo `get_x` e il programma esegue `c.x := 1`
- **THEN** l'esecuzione fallisce con `class m.C: x is read-only`

#### Scenario: sola scrittura
- **WHEN** la classe `C` di `m.cpl` ha solo `set_x` e il programma esegue `? c.x`
- **THEN** l'esecuzione fallisce con `class m.C: x is write-only`

#### Scenario: nome assente
- **WHEN** la classe `C` di `m.cpl` non ha ne' `k` ne' `get_k` ne' `set_k` e il programma legge `c.k`
- **THEN** l'esecuzione fallisce con `name 'k' not found in istance of class m.C`

### Requirement: Forma degli accessori

Alla definizione della classe, considerando anche i membri ereditati, un membro `get_X` SHALL
essere una func senza parametri e un membro `set_X` una proc con esattamente un parametro, non
variadico e non per referenza; altrimenti la definizione SHALL fallire con `class <C>: get_X must be a func with no parameters` o `class <C>: set_X must be a proc with one parameter`. Un
membro chiamato esattamente `get_` o `set_` non e' un accessore.

#### Scenario: getter con parametri
- **WHEN** la classe `C` di `m.cpl` dichiara `func int get_x(int k)`
- **THEN** la definizione della classe fallisce con `class m.C: get_x must be a func with no parameters`

#### Scenario: setter func
- **WHEN** la classe `C` di `m.cpl` dichiara `func int set_x(int n)`
- **THEN** la definizione della classe fallisce con `class m.C: set_x must be a proc with one parameter`

#### Scenario: attributo con il nome di un accessore
- **WHEN** la classe `C` di `m.cpl` dichiara `var int get_x`
- **THEN** la definizione della classe fallisce con `class m.C: get_x must be a func with no parameters`

### Requirement: Un accessore non convive con un membro dello stesso nome

Alla definizione della classe, considerando anche i membri ereditati, SHALL NOT esistere un
membro `X` insieme a `get_X` o a `set_X`; altrimenti la definizione SHALL fallire con `class <C>:
X is both a member and an accessor`, dove `<C>` e' la classe la cui definizione li mette insieme.

#### Scenario: campo e getter nella stessa classe
- **WHEN** la classe `C` di `m.cpl` dichiara `var int x` e `func int get_x()`
- **THEN** la definizione della classe fallisce con `class m.C: x is both a member and an accessor`

#### Scenario: campo nella derivata
- **WHEN** `class B` di `m.cpl` dichiara `func int get_x()` e `class D(B)` dichiara `var int x`
- **THEN** la definizione di `D` fallisce con `class m.D: x is both a member and an accessor`, e `B` resta valida

### Requirement: get_X e set_X hanno lo stesso tipo

Quando la classe ha, propri o ereditati, sia `get_X` sia `set_X`, il tipo del risultato di
`get_X` e il tipo del parametro di `set_X` SHALL essere uguali (ciascuno sottotipo dell'altro);
altrimenti la definizione SHALL fallire con `class <C>: get_X and set_X have different types (<tipo
del risultato>, <tipo del parametro>)`.

#### Scenario: tipi diversi
- **WHEN** la classe `C` di `m.cpl` dichiara `func int get_x()` e `proc set_x(int|str n)`
- **THEN** la definizione della classe fallisce con `class m.C: get_x and set_x have different types (int, int|str)`

#### Scenario: setter aggiunto da una derivata
- **WHEN** `class B` di `m.cpl` dichiara `func int get_x()` e `class D(B)` dichiara `proc set_x(str s)`
- **THEN** la definizione di `D` fallisce con `class m.D: get_x and set_x have different types (int, str)`

#### Scenario: tipi uguali
- **WHEN** la classe dichiara `func float get_f()` e `proc set_f(float g)`
- **THEN** la definizione della classe riesce
