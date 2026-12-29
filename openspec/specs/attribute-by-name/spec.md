# attribute-by-name Specification

## Purpose
I metodi `LoadAttr`, `StoreAttr` e `AttrType` di ogni istanza: leggere, scrivere e conoscere il tipo di un attributo già dichiarato con il nome
deciso a runtime, con le stesse regole di `o.x`.

## Requirements

### Requirement: LoadAttr legge un membro per nome

`o.LoadAttr(name)`, con `o` un'istanza, SHALL dare il valore di `o.x` con `x` il testo di `name`: attributi propri ed ereditati, accessori, stati, enum e membri
inoltrati a un delegato, con gli stessi errori. Per un metodo SHALL dare il metodo legato all'istanza.

#### Scenario: un attributo
- **WHEN** `C` ha `var int x := 1` e il programma esegue `var C c := C()`, `var str n := "x"`, `? c.LoadAttr(n)`
- **THEN** stampa `1`

#### Scenario: un metodo
- **WHEN** `C` ha `proc m(int a)` con `x := x + a` e il programma esegue `var any f := c.LoadAttr("m")`, `f(5)`, `? c.x`
- **THEN** stampa `6`

#### Scenario: un T! senza valore
- **WHEN** con `-c` si legge con `LoadAttr("d")` un attributo `var date! d`, dentro un `with`, mai assegnato
- **THEN** l'errore e' `d: used before being assigned`

### Requirement: StoreAttr scrive un attributo per nome

`o.StoreAttr(name, value)` SHALL fare `o.x := value` con `x` il testo di `name`: promozione, accessori, deleghe, stati, invarianti ed eventi compresi, con gli stessi errori. Non
SHALL creare attributi.

#### Scenario: una scrittura
- **WHEN** il programma esegue `c.StoreAttr("x", 7)` e `? c.x`
- **THEN** stampa `7`

#### Scenario: un metodo
- **WHEN** il programma esegue `c.StoreAttr("m", nil)`, con `m` un metodo di `C`
- **THEN** l'errore e' `m: a constant cannot be assigned`

#### Scenario: un attributo osservato
- **WHEN** `s` e' un attributo con cui un `observer s.e` si collega e il programma lo assegna con `StoreAttr("s", v)`
- **THEN** l'osservatore riceve gli eventi `e` di `v`

### Requirement: StoreAttr controlla sempre il tipo

`StoreAttr` SHALL controllare che il valore stia nel tipo dichiarato dell'attributo, o del parametro di `set_x`, anche senza `--typecheck`. Un valore rifiutato SHALL lasciare
l'attributo com'era.

#### Scenario: senza opzioni
- **WHEN** `x` e' un `int` e il programma, eseguito senza opzioni, chiama `c.StoreAttr("x", "a")`
- **THEN** l'errore dice che il valore `is not compatible with type int`, e `c.x` non cambia

#### Scenario: un contenitore
- **WHEN** `v` e' un `array[int]` e il programma, eseguito senza opzioni, chiama `c.StoreAttr("v", ["a"])`
- **THEN** l'errore dice che il valore `is not compatible with type array[int]`

#### Scenario: promozione
- **WHEN** `f` e' un `float` e il programma esegue `c.StoreAttr("f", 1)` e `? c.f`
- **THEN** stampa `1.0`

### Requirement: AttrType da' il tipo dichiarato

`o.AttrType(name)` SHALL dare il tipo dichiarato dell'attributo, `nil` per `any`; di un accessore il tipo del risultato di `get_x`, o del parametro di `set_x` se manca `get_x`. Un membro
che non e' un attributo SHALL dare `<x> is not an attribute of <m>.<C>`.

#### Scenario: un attributo
- **WHEN** `C` ha `var date! d := #2026-01-01#` e il programma esegue `var any t := c.AttrType("d")` e `? t, " ", is(1, t)`
- **THEN** stampa `date! false`

#### Scenario: un metodo
- **WHEN** `m` e' un metodo di `C` e il programma, nel modulo `a`, esegue `c.AttrType("m")`
- **THEN** l'errore e' `m is not an attribute of a.C`

### Requirement: I nomi raggiungibili

`LoadAttr`, `StoreAttr` e `AttrType` SHALL raggiungere solo i nomi che l'istanza definisce e che il punto raggiunge. Un nome assente, un nome interno con un punto e un metodo comune che la classe
non dichiara (`Clone`, `Print`, `LoadAttr`, `StoreAttr`, `AttrType`) SHALL dare `name '<x>' not found in istance of class <m>.<C>`.

#### Scenario: un nome assente
- **WHEN** il programma esegue `c.LoadAttr("zz")` nel modulo `m`
- **THEN** l'errore e' `name 'zz' not found in istance of class m.C`

#### Scenario: un nome interno
- **WHEN** `C` ha un attributo con un valore iniziale e il programma esegue `c.LoadAttr("campi.init")`
- **THEN** l'errore e' `name 'campi.init' not found in istance of class m.C`

#### Scenario: un nome local
- **WHEN** `C` dichiara `var int k local` e un suo metodo esegue `this.LoadAttr("k")`
- **THEN** l'errore e' `k is local to class m.C`

### Requirement: Solo sulle istanze

`LoadAttr`, `StoreAttr` e `AttrType` SHALL esistere solo sulle istanze di una classe, con il punto: non sulle classi, sui moduli, ne' con il nome nudo in un metodo. `v.Dict` SHALL NOT elencarli.

#### Scenario: sulla classe
- **WHEN** il programma esegue `C.LoadAttr("x")` nel modulo `m`
- **THEN** l'errore e' `name 'LoadAttr' not found in class m.C`

### Requirement: Nessuna classe li ridefinisce

Un membro di una classe chiamato `LoadAttr`, `StoreAttr` o `AttrType`, o un accessore con quel nome, SHALL essere un errore di compilazione contato. Fuori dalle classi i tre nomi SHALL restare liberi.

#### Scenario: un metodo
- **WHEN** una classe dichiara `func any LoadAttr(str n)`
- **THEN** il compilatore dice `'LoadAttr' is a method of every instance and cannot be declared in a class`

#### Scenario: una func del modulo
- **WHEN** un modulo dichiara `func any LoadAttr(str n)`
- **THEN** compila senza errori

### Requirement: Non raggiungibili da ipc

Un altro processo SHALL NOT poter chiamare `LoadAttr`, `StoreAttr` e `AttrType` su un oggetto offerto con `ipc.Register`.

#### Scenario: un Proxy
- **WHEN** un client esegue `p.LoadAttr("x")` su un `Proxy` di un oggetto registrato `conti`
- **THEN** l'errore e' `ipc: conti: method 'LoadAttr' not found`
