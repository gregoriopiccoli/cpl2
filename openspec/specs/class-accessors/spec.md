# class-accessors Specification

## Purpose
Definisce gli accessori di una classe: i metodi `get_X` e `set_X` che rendono `o.X` e `o.X := v`
una lettura e una scrittura calcolate con la sintassi di un campo, con forma e coerenza dei tipi
controllate quando la classe e' definita.

## Requirements

### Requirement: o.X legge tramite get_X

Quando un'istanza non ha un membro `X` e la sua classe ha, proprio o ereditato, un metodo
`get_X`, la lettura qualificata `o.X` (anche `this.X` in un metodo) SHALL chiamare `get_X()`
sull'istanza e valere il suo risultato. `X` SHALL coincidere esattamente, maiuscole comprese, con
la parte del nome che segue `get_`.

#### Scenario: valore calcolato
- **WHEN** `class C` dichiara `var int v := 3` e `func int get_doppio()` con `result := v*2`, e il programma esegue `? C().doppio`
- **THEN** stampa `6`

#### Scenario: tramite this
- **WHEN** un metodo di `C` esegue `? this.doppio`
- **THEN** stampa lo stesso valore di `? this.get_doppio()`

#### Scenario: accessore ereditato e ridefinito
- **WHEN** `class B` dichiara `func str get_nome()` con `result := "B"`, `class D(B)` lo ridefinisce con `result := "D"`, e il programma esegue `var B b := D()` e `? b.nome`
- **THEN** stampa `D`

#### Scenario: errore nell'accessore
- **WHEN** il corpo di `get_x` fallisce con un errore a runtime durante `? o.x`
- **THEN** l'errore riporta la riga del corpo di `get_x`, come per una chiamata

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
- **THEN** l'esecuzione fallisce con `n: il valore a non e' compatibile con il tipo int`

### Requirement: Accessore in sola lettura o in sola scrittura

Con `get_X` e senza `set_X`, `o.X := v` SHALL fallire con `class <C>: X e' in sola lettura`; con
`set_X` e senza `get_X`, la lettura `o.X` SHALL fallire con `class <C>: X e' in sola scrittura`.
`<C>` e' la classe dell'istanza, qualificata con il modulo. Un nome che non e' ne' membro ne'
accessore SHALL dare l'errore di oggi.

#### Scenario: sola lettura
- **WHEN** la classe `C` di `m.cpl` ha solo `get_x` e il programma esegue `c.x := 1`
- **THEN** l'esecuzione fallisce con `class m.C: x e' in sola lettura`

#### Scenario: sola scrittura
- **WHEN** la classe `C` di `m.cpl` ha solo `set_x` e il programma esegue `? c.x`
- **THEN** l'esecuzione fallisce con `class m.C: x e' in sola scrittura`

#### Scenario: nome assente
- **WHEN** la classe `C` di `m.cpl` non ha ne' `k` ne' `get_k` ne' `set_k` e il programma legge `c.k`
- **THEN** l'esecuzione fallisce con `name 'k' not found in istance of class m.C`

### Requirement: Gli accessori valgono solo nell'accesso qualificato a un'istanza

Un nome nudo `X` in un metodo SHALL NOT chiamare `get_X`/`set_X`: resta cercato fra i locali,
i membri dell'istanza e il modulo. L'accesso `C.X` alla classe SHALL NOT usare gli accessori.
`get_X` e `set_X` SHALL restare metodi normali, chiamabili come `o.get_X()` e `o.set_X(v)`.

#### Scenario: nome nudo in un metodo
- **WHEN** la classe ha `get_x`, il modulo non dichiara `x` e un metodo esegue `? x`
- **THEN** l'esecuzione fallisce con l'errore di un nome non trovato, come oggi

#### Scenario: chiamata diretta
- **WHEN** la classe ha `func int get_x()` e il programma esegue `? c.get_x()`
- **THEN** stampa il risultato di `get_x`

### Requirement: Forma degli accessori

Alla definizione della classe, considerando anche i membri ereditati, un membro `get_X` SHALL
essere una func senza parametri e un membro `set_X` una proc con esattamente un parametro, non
variadico e non per referenza; altrimenti la definizione SHALL fallire con `class <C>: get_X deve
essere una func senza parametri` o `class <C>: set_X deve essere una proc con un parametro`. Un
membro chiamato esattamente `get_` o `set_` non e' un accessore.

#### Scenario: getter con parametri
- **WHEN** la classe `C` di `m.cpl` dichiara `func int get_x(int k)`
- **THEN** la definizione della classe fallisce con `class m.C: get_x deve essere una func senza parametri`

#### Scenario: setter func
- **WHEN** la classe `C` di `m.cpl` dichiara `func int set_x(int n)`
- **THEN** la definizione della classe fallisce con `class m.C: set_x deve essere una proc con un parametro`

#### Scenario: attributo con il nome di un accessore
- **WHEN** la classe `C` di `m.cpl` dichiara `var int get_x`
- **THEN** la definizione della classe fallisce con `class m.C: get_x deve essere una func senza parametri`

### Requirement: Un accessore non convive con un membro dello stesso nome

Alla definizione della classe, considerando anche i membri ereditati, SHALL NOT esistere un
membro `X` insieme a `get_X` o a `set_X`; altrimenti la definizione SHALL fallire con `class <C>:
X e' sia un membro sia un accessore`, dove `<C>` e' la classe la cui definizione li mette insieme.

#### Scenario: campo e getter nella stessa classe
- **WHEN** la classe `C` di `m.cpl` dichiara `var int x` e `func int get_x()`
- **THEN** la definizione della classe fallisce con `class m.C: x e' sia un membro sia un accessore`

#### Scenario: campo nella derivata
- **WHEN** `class B` di `m.cpl` dichiara `func int get_x()` e `class D(B)` dichiara `var int x`
- **THEN** la definizione di `D` fallisce con `class m.D: x e' sia un membro sia un accessore`, e `B` resta valida

### Requirement: get_X e set_X hanno lo stesso tipo

Quando la classe ha, propri o ereditati, sia `get_X` sia `set_X`, il tipo del risultato di
`get_X` e il tipo del parametro di `set_X` SHALL essere uguali (ciascuno sottotipo dell'altro);
altrimenti la definizione SHALL fallire con `class <C>: get_X e set_X hanno tipi diversi (<tipo
del risultato>, <tipo del parametro>)`.

#### Scenario: tipi diversi
- **WHEN** la classe `C` di `m.cpl` dichiara `func int get_x()` e `proc set_x(int|str n)`
- **THEN** la definizione della classe fallisce con `class m.C: get_x e set_x hanno tipi diversi (int, int|str)`

#### Scenario: setter aggiunto da una derivata
- **WHEN** `class B` di `m.cpl` dichiara `func int get_x()` e `class D(B)` dichiara `proc set_x(str s)`
- **THEN** la definizione di `D` fallisce con `class m.D: get_x e set_x hanno tipi diversi (int, str)`

#### Scenario: tipi uguali
- **WHEN** la classe dichiara `func float get_f()` e `proc set_f(float g)`
- **THEN** la definizione della classe riesce
