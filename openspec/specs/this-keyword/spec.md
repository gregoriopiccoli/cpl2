# this-keyword Specification

## Purpose

Definisce la parola chiave `this`: l'istanza su cui lavora un metodo, oppure il modulo quando
il codice e' fuori dalle classi, l'istanza in costruzione negli inizializzatori degli attributi,
e l'eccezione dei predicati dei tipi dipendenti.

## Requirements

### Requirement: in un metodo this vale l'istanza
In una func/proc dichiarata in una classe, `this` SHALL valere l'istanza su cui il metodo e'
stato chiamato. Un metodo ereditato SHALL ricevere l'istanza della classe derivata su cui e'
chiamato.

#### Scenario: restituisce l'istanza
- **WHEN** `class P` dichiara `var int x := 1` e `func any me()` con `result := this`, e il programma esegue `var any p := P()`, `p.x := 5` e `? p.me().x`
- **THEN** stampa `5`

#### Scenario: metodo ereditato
- **WHEN** `class B` dichiara `func any me()` con `result := this`, `class D(B)` dichiara `var int k := 3`, e il programma stampa `D().me().k`
- **THEN** stampa `3`

#### Scenario: stampa
- **WHEN** nel modulo `this_kw` un metodo di `class P` con `var int x := 1` esegue `? this`
- **THEN** stampa la stessa riga che stampa `? p` per quell'istanza, `<instance of this_kw.P>`

### Requirement: this.nome accede ai membri dell'istanza
`this.nome` e `this.nome := valore` in un metodo SHALL leggere e assegnare il membro
dell'istanza con le regole dell'accesso qualificato a un'istanza (metodi legati, promozione
int -> float, `--typecheck`, stessi errori per un nome assente). `this.m(...)` SHALL chiamare
il metodo sull'istanza.

#### Scenario: campo coperto da un parametro
- **WHEN** `class P` dichiara `var int x := 0` e `proc set(int x)` con `this.x := x`, e il programma esegue `var any p := P()`, `p.set(9)` e `? p.x`
- **THEN** stampa `9`

#### Scenario: chiamata di un altro metodo
- **WHEN** `class P` dichiara `func int uno()` che restituisce `1` e `func int due()` con `result := this.uno()+1`, e il programma stampa `P().due()`
- **THEN** stampa `2`

#### Scenario: override visto tramite this
- **WHEN** `class B` dichiara `func str nome()` che restituisce `"B"` e `func str chi()` con `result := this.nome()`, `class D(B)` ridefinisce `nome()` restituendo `"D"`, e il programma stampa `D().chi()`
- **THEN** stampa `D`

#### Scenario: promozione su un campo float
- **WHEN** `class P` dichiara `var float f := 0.5` e `proc p()` con `this.f := 2`, e il programma esegue il metodo e stampa `f` dell'istanza
- **THEN** stampa `2.0`

#### Scenario: assegnamento rifiutato
- **WHEN** con `--typecheck` `class P` dichiara `var int x := 0` e un suo metodo esegue `this.x := "a"`
- **THEN** l'esecuzione fallisce con `x: value a is not compatible with type int`

#### Scenario: membro assente
- **WHEN** un metodo di `class P`, che non ha `k`, esegue `? this.k`
- **THEN** l'esecuzione fallisce con lo stesso messaggio di `p.k` su un'istanza di `P`

### Requirement: this e' un valore passabile
In un metodo `this` SHALL poter essere memorizzato in una variabile, passato come argomento,
restituito e confrontato come ogni altro riferimento all'istanza: SHALL essere lo stesso
oggetto dell'istanza, non una copia.

#### Scenario: passato a una func del modulo
- **WHEN** il modulo dichiara `proc azzera(any o)` con `o.x := 0`, `class P` dichiara `var int x := 4` e `proc reset()` con `azzera(this)`, e il programma esegue `var any p := P()`, `p.reset()` e `? p.x`
- **THEN** stampa `0`

### Requirement: fuori dalle classi this vale il modulo
Al livello del modulo e in una func/proc del modulo, `this` SHALL valere il modulo in cui e'
scritto, con lo stesso comportamento di `thismodule` (valore, `this.nome` in lettura,
scrittura e chiamata).

#### Scenario: livello del modulo
- **WHEN** il modulo `this_kw` esegue `? this`
- **THEN** stampa `<module this_kw>`

#### Scenario: nome del modulo coperto da un parametro
- **WHEN** il modulo dichiara `var int x := 7` e `func int f(int x)` con `result := x*100+this.x`, e il programma stampa `f(3)`
- **THEN** stampa `307`

#### Scenario: stesso valore di thismodule
- **WHEN** una proc del modulo esegue `this.g := 4` e poi il programma stampa `thismodule.g`
- **THEN** stampa `4`

### Requirement: negli inizializzatori degli attributi this vale l'istanza
L'inizializzatore di un attributo (`var`/`const` nel corpo di una classe, fuori dai metodi) e'
compilato come il corpo di un metodo: `this` SHALL valere l'istanza in costruzione, con gli
attributi gia' inizializzati prima nel testo.

#### Scenario: inizializzatore di un campo
- **WHEN** si esegue `class C` con `var int x := 1`, `var int y := this.x + 1` e `var any me := this`, poi `var C c := C()`, `? c.y, " ", c.me.y`, `c.me.x := 5` e `? c.x`
- **THEN** il programma compila senza errori e stampa `2 2` e poi `5`

### Requirement: nei predicati with dei tipi this resta il valore controllato
Dentro il predicato `with` di un tipo (`type T with ...`, `var T with ... nome`), `this` SHALL
compilare come oggi, cioe' come lettura del nome `this`, indipendentemente da dove compare la
dichiarazione (modulo, func, metodo).

#### Scenario: tipo dipendente
- **WHEN** si compila `type int with this>0 positive`
- **THEN** il p-code del predicato contiene `LOAD this`, identico a quello prodotto prima del change

#### Scenario: dichiarazione in un metodo
- **WHEN** un metodo contiene `var int with this<0 jj`
- **THEN** il predicato emette `LOAD this` e non il p-code dell'istanza

### Requirement: un accesso tramite this non blocca il nome nella classe
Un nome usato da un metodo **solo** nella forma `this.nome` SHALL NOT essere bloccato dalla
classe (`CLASSUSE`).

#### Scenario: membro aggiunto dalla derivata
- **WHEN** il modulo dichiara `var int limite := 10`, `class B` ha `func int l()` con `result := this.limite`, `class D(B)` dichiara `var int limite := 99`, e il programma stampa `D().l()`
- **THEN** `D` viene creata senza errori e stampa `99`

### Requirement: this e' una parola riservata
Fuori dai predicati `with` dei tipi, `this` SHALL NOT poter essere dichiarato come nome ne'
essere il destinatario di un assegnamento nudo: questi usi SHALL essere errori di sintassi.

#### Scenario: dichiarazione rifiutata
- **WHEN** si compila `var int this := 1`
- **THEN** il compilatore segnala `syntax error: unexpected reserved word 'this'` ed esce con un codice diverso da 0

#### Scenario: assegnamento nudo rifiutato
- **WHEN** un metodo contiene `this := nil`
- **THEN** il compilatore segnala un errore di sintassi

### Requirement: compatibilita' del p-code
Il p-code dei sorgenti che non usano `this` fuori dai predicati `with` SHALL restare byte per
byte quello di oggi.

#### Scenario: fixture esistenti
- **WHEN** si ricompilano le fixture di `test/`
- **THEN** i `.pcd` prodotti sono identici a quelli del compilatore precedente
