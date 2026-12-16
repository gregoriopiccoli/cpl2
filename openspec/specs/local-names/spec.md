# local-names Specification

## Purpose
Permette di dichiarare `local` un membro di classe o un nome di modulo, raggiungibile solo come nome
nudo dal codice della classe (e delle derivate) o del modulo, mai con il punto da fuori.

## Requirements

### Requirement: Dove si dichiara local
`local` SHALL essere ammesso dopo una dichiarazione `var`/`const` (vale per tutti i nomi della lista)
e dopo i parametri di una func o proc, solo al livello di modulo fuori dai blocchi e nel corpo di una
classe. Altrove SHALL essere l'errore di compilazione contato `'local' is allowed only at module
level and in a class body`. Il p-code dei sorgenti che non usano `local` SHALL restare identico.
Dopo una dichiarazione `var`, `local` e `const` in coda SHALL essere ammessi in qualunque ordine.

#### Scenario: local in una funzione
- **WHEN** si compila `func int f()`, `var int y := 1 local`, `result := y`, `end`
- **THEN** il compilatore esce con codice 1 e riporta alla riga 2 `'local' is allowed only at module level and in a class body`

#### Scenario: local in un blocco
- **WHEN** si compila `if true`, `var int y := 1 local`, `end`
- **THEN** il compilatore esce con codice 1 e riporta alla riga 2 lo stesso errore

#### Scenario: lista di nomi
- **WHEN** si esegue il modulo `m` con `class C`, `var int a, b := 2 local`, `end`, `? C().a`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:4: a is local to class m.C`

#### Scenario: local e const in coda
- **WHEN** si compilano `var int a := 1 local const` e `var int a := 1 const local` al livello del modulo
- **THEN** entrambi compilano con codice 0 e producono lo stesso `.pcd` di `const int a := 1 local`

#### Scenario: local con const in coda in una funzione
- **WHEN** si compila `func int f()`, `var int y := 1 const local`, `result := y`, `end`
- **THEN** il compilatore esce con codice 1 e riporta alla riga 2 `'local' is allowed only at module level and in a class body`

### Requirement: Un membro local si usa con il nome nudo
Nei metodi della classe che lo dichiara e delle classi derivate (anche in altri moduli) un attributo
o un metodo `local` SHALL essere leggibile, assegnabile e chiamabile con il nome nudo, con le regole
di sempre (promozione, `--typecheck`, `const`). Gli inizializzatori degli attributi SHALL poterlo
usare allo stesso modo.

#### Scenario: attributo letto e scritto da un metodo
- **WHEN** si esegue `class C`, `var int x := 1 local`, `func int inc()`, `x := x + 1`, `result := x`, `end`, `end`, `? C().inc()`
- **THEN** stampa `2`

#### Scenario: classe derivata
- **WHEN** si esegue `class B`, `var int x := 5 local`, `end`, `class D(B)`, `func int leggi()`, `result := x`, `end`, `end`, `? D().leggi()`
- **THEN** stampa `5`

#### Scenario: metodo local chiamato dalla classe
- **WHEN** si esegue `class C`, `func int segreto() local`, `result := 7`, `end`, `func int pubblico()`, `result := segreto()`, `end`, `end`, `? C().pubblico()`
- **THEN** stampa `7`

### Requirement: Un membro local non si raggiunge con il punto
Un accesso con il punto a un membro `local`, in lettura, scrittura o chiamata, SHALL essere l'errore
a runtime `<nome> is local to class <modulo>.<Classe>`, dove la classe e' quella dell'oggetto
raggiunto (dell'istanza, o la classe stessa per `C.x`). Vale per ogni istanza, anche della stessa
classe dentro un suo metodo, e per `this.x`. Il valore SHALL restare invariato.

#### Scenario: lettura da fuori
- **WHEN** si esegue il modulo `m` con `class C`, `var int x := 1 local`, `end`, `var C c := C()`, `? c.x`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:5: x is local to class m.C`

#### Scenario: scrittura da fuori
- **WHEN** si esegue il modulo `m` con `class C`, `var int x := 1 local`, `end`, `var C c := C()`, `c.x := 2`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:5: x is local to class m.C`

#### Scenario: altra istanza della stessa classe
- **WHEN** si esegue il modulo `m` con `class C`, `var int x := 1 local`, `func int somma(C altro)`, `result := x + altro.x`, `end`, `end`, `? C().somma(C())`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:4: x is local to class m.C`

#### Scenario: metodo local chiamato da fuori
- **WHEN** si esegue il modulo `m` con `class C`, `proc p() local`, `end`, `end`, `C().p()`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:5: p is local to class m.C`

#### Scenario: dalla classe
- **WHEN** si esegue il modulo `m` con `class C`, `var int x local`, `end`, `? C.x`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:4: x is local to class m.C`

#### Scenario: this.x su un membro ereditato
- **WHEN** il modulo `q` dichiara `class B` con `var int x := 1 local`, e si esegue il modulo `m` con `import q`, `class D(q.B)`, `func int f()`, `result := this.x`, `end`, `end`, `? D().f()`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:4: x is local to class m.D`

#### Scenario: try/catch
- **WHEN** si esegue `class C`, `var int x := 1 local`, `end`, `try`, `? C().x`, `catch (error e)`, `? e.Message()`, `end`
- **THEN** stampa `x is local to class m.C` e l'esecuzione continua

### Requirement: inherited raggiunge i metodi local della base
`inherited(...)` e `inherited.m(...)` in un metodo SHALL chiamare il metodo della base anche quando e'
`local`, perche' agiscono sull'istanza corrente.

#### Scenario: inherited.m su un metodo local
- **WHEN** si esegue `class B`, `func int base() local`, `result := 3`, `end`, `end`, `class D(B)`, `func int f()`, `result := inherited.base() + 1`, `end`, `end`, `? D().f()`
- **THEN** stampa `4`

### Requirement: Un nome di modulo local si usa solo nel modulo
Una variabile, costante, func o proc `local` di un modulo SHALL essere usabile con il nome nudo dal
codice del modulo, anche dalle sue func, proc e metodi. Raggiunto con il punto da un altro modulo
(`q1.x`, `q1.x := v`, `q1.f()`) SHALL essere l'errore a runtime `<nome> is local to module <modulo>`.

#### Scenario: uso interno
- **WHEN** il modulo `q1` dichiara `var int x := 5 local`, `func int doppio() local`, `result := x * 2`, `end`, `func int g()`, `result := doppio() + x`, `end`, e il programma esegue `import q1`, `? q1.g()`
- **THEN** stampa `15`

#### Scenario: lettura da un altro modulo
- **WHEN** con lo stesso `q1` si esegue il modulo `m` con `import q1`, `? q1.x`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:2: x is local to module q1`

#### Scenario: chiamata da un altro modulo
- **WHEN** con lo stesso `q1` si esegue il modulo `m` con `import q1`, `? q1.doppio()`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:2: doppio is local to module q1`

#### Scenario: scrittura da un altro modulo
- **WHEN** con lo stesso `q1` si esegue il modulo `m` con `import q1`, `q1.x := 1`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:2: x is local to module q1`

### Requirement: Il compilatore rifiuta this.x e thismodule.x su un nome local
Quando lo scope sa che un nome e' `local` (un membro dichiarato nella classe che si sta compilando,
un nome dichiarato prima nel modulo), `this.<nome>` in un metodo e `thismodule.<nome>`, in lettura,
scrittura o chiamata, SHALL essere l'errore di compilazione contato `'<nome>' is local: use the bare
name`. Gli altri casi restano errori a runtime.

#### Scenario: this.x
- **WHEN** si compila `class C`, `var int x local`, `proc p()`, `this.x := 1`, `end`, `end`
- **THEN** il compilatore esce con codice 1 e riporta alla riga 4 `'x' is local: use the bare name`

#### Scenario: thismodule.x
- **WHEN** si compila `var int x := 1 local`, `? thismodule.x`
- **THEN** il compilatore esce con codice 1 e riporta alla riga 2 `'x' is local: use the bare name`
