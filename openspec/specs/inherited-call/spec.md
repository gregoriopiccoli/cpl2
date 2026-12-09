# inherited-call Specification

## Purpose
Definisce `inherited`: la chiamata, dentro un metodo, della versione di un metodo definita nelle basi
della classe in cui il metodo è scritto, eseguita sull'istanza corrente.

## Requirements

### Requirement: inherited(args) chiama la versione della base dello stesso metodo
In un metodo `m` della classe `C`, `inherited(args)` SHALL chiamare sull'istanza corrente il metodo `m`
definito nelle basi di `C`, con gli argomenti dati (posizionali, per nome, `@v`, `x!`). Se il metodo
della base è una func il valore SHALL essere il suo risultato, se è una proc `nil`.

#### Scenario: proc ridefinita
- **WHEN** viene eseguito `q.cpl`: `base.p(int i)` stampa `p di base i:` e `i`, `derivata.p(int i)` stampa `p in derivata i:` e `i` e poi chiama `inherited(i+1)`, e `derivata().p(10)`
- **THEN** vengono stampati `p in derivata i:10` e `p di base i:11`

#### Scenario: func con risultato
- **WHEN** `A.area()` ritorna `1.0` e `B(A).area()` ritorna `inherited() + 1.0`, e viene eseguito `? B().area()`
- **THEN** viene stampato `2.0`

#### Scenario: Init della base
- **WHEN** `A` ha `proc Init(int x)` che assegna `this.x := x`, `B(A)` ha `proc Init(int x)` che chiama `inherited(x * 2)`, e viene eseguito `? B(3).x`
- **THEN** viene stampato `6`

#### Scenario: argomento per nome
- **WHEN** `B.p(int a, int b)` chiama `inherited(b := b, a := a + 1)` e `A.p(int a, int b)` stampa `a` e `b`, con `B().p(1, 2)`
- **THEN** vengono stampati `2` e `2`

### Requirement: inherited.m(args) chiama un metodo qualsiasi della base
`inherited.n` SHALL dare il metodo `n` definito nelle basi della classe in cui è scritto, legato
all'istanza corrente, anche se la classe dell'istanza ridefinisce `n`.

#### Scenario: un altro metodo della base
- **WHEN** `A` ha `func str nome()` che ritorna `"A"`, `B(A)` ridefinisce `nome()` che ritorna `"B"` e ha `func str due()` che ritorna `nome() + inherited.nome()`, e viene eseguito `? B().due()`
- **THEN** viene stampato `BA`

### Requirement: La base è quella della classe in cui il metodo è scritto
La base SHALL essere quella della classe che contiene il testo di `inherited`, non quella della classe
dell'istanza; il metodo trovato in una base SHALL essere la versione visibile in quella base, propria o
ereditata da un suo antenato. Una classe e la sua base possono stare in moduli diversi.

#### Scenario: nessuna ricorsione con tre livelli
- **WHEN** `A.area()` ritorna `1.0`, `B(A).area()` ritorna `inherited.area() + 1.0`, `D(B)` non ridefinisce `area`, e viene eseguito `? D().area()`
- **THEN** viene stampato `2.0`

#### Scenario: metodo del nonno
- **WHEN** `A.p()` stampa `A`, `B(A)` non ridefinisce `p`, `C(B).p()` chiama `inherited()`, e viene eseguito `C().p()`
- **THEN** viene stampato `A`

#### Scenario: base importata
- **WHEN** il modulo `m` definisce `A` con `func int f()` che ritorna `1`, e un programma con `import m` definisce `B(m.A)` con `f()` che ritorna `inherited() + 10`
- **THEN** `? B().f()` stampa `11`

### Requirement: Errori di compilazione
`inherited` fuori da un metodo (modulo, func o proc del modulo, corpo di classe, inizializzatori di
attributo) SHALL essere l'errore `inherited outside a method`; in un metodo di una classe senza basi
SHALL essere l'errore `inherited in a class without base classes`. Entrambi sono posizionati e contati
nel codice di uscita.

#### Scenario: fuori da un metodo
- **WHEN** si compila un modulo con `proc p()` che contiene `inherited()`
- **THEN** il compilatore stampa `inherited outside a method` ed esce con codice almeno 1

#### Scenario: classe senza basi
- **WHEN** si compila `class A` con `proc p()` che contiene `inherited()`
- **THEN** il compilatore stampa `inherited in a class without base classes` ed esce con codice almeno 1

### Requirement: Errori a runtime
Se nessuna base definisce il nome SHALL essere l'errore `inherited: no base class of <m>.C defines p`; se
il nome della base è un attributo `inherited: x is not a method`. Gli errori SHALL essere sulla riga di
`inherited`.

#### Scenario: nessuna base lo definisce
- **WHEN** `B(A).q()` chiama `inherited()` e `A` non ha `q`
- **THEN** l'esecuzione fallisce con `inherited: no base class of <modulo>.B defines q`

#### Scenario: attributo
- **WHEN** `A` ha `var int x` e `B(A).f()` legge `inherited.x`
- **THEN** l'esecuzione fallisce con `inherited: x is not a method`

### Requirement: Ambiguità fra le basi
Se due basi definiscono il nome con metodi diversi SHALL essere l'errore `inherited: p is ambiguous in
<m>.C: call A1.p or A2.p`, con le basi che lo definiscono, ciascuna con il nome semplice se è nello
stesso modulo di `C` e come `<modulo>.<nome>` altrimenti. Uno stesso metodo arrivato per due strade
SHALL NOT essere ambiguo.

#### Scenario: ambiguo
- **WHEN** `A1` e `A2` definiscono ciascuna `p()`, `C(A1, A2)` ridefinisce `p()` che chiama `inherited()`
- **THEN** l'esecuzione fallisce con `inherited: p is ambiguous in <modulo>.C: call A1.p or A2.p`

### Requirement: Nessun costo per le altre chiamate
Il p-code dei programmi senza `inherited` SHALL restare identico, e il percorso delle chiamate di
funzioni e metodi SHALL restare invariato (stessi `Ir` di callgrind su `fib(22)` e su un ciclo di
chiamate di metodo).

#### Scenario: programmi esistenti
- **WHEN** si compilano i fixture esistenti
- **THEN** il p-code è identico a quello prodotto prima della modifica

### Requirement: Chiamata qualificata con una base diretta
In un metodo della classe `C`, `X.m` SHALL dare il metodo `m` della base `X` legato all'istanza corrente,
e `X.m(args)` SHALL chiamarlo, quando `X` è scritto nell'elenco delle basi di `C` (anche con il punto,
`m.A`) e non è un nome locale del metodo. Il metodo SHALL essere la versione visibile in `X` (propria o
ereditata da un suo antenato), cercata solo in `X`, quindi mai ambigua.

#### Scenario: due basi
- **WHEN** viene eseguito `q.cpl` con `ddd(derivata, d2)` il cui `p(int i)` stampa `p in ddd i:` e `i`, poi chiama `derivata.p(i)` e `d2.p(i)`, con `ddd().p(1)`
- **THEN** vengono stampati `p in ddd i:1`, `p in derivata i:1`, `p di base i:2` e `p in d2 i:1`

#### Scenario: func della base con il risultato
- **WHEN** `ddd` ha `func int g()` che ritorna `d2.f() + 1` e `base.f()` ritorna `100`
- **THEN** `? ddd().g()` stampa `101`

#### Scenario: base con il punto
- **WHEN** il modulo `m` definisce `A` con `func int f()` che ritorna `1`, e un programma con `import m` definisce `B(m.A)` con `f()` che ritorna `m.A.f() + 10`
- **THEN** `? B().f()` stampa `11`

#### Scenario: il metodo come valore
- **WHEN** in un metodo di `B(A)` viene eseguito `var any g := A.f` e poi `? g()`
- **THEN** viene stampato il risultato di `A.f` sull'istanza corrente

#### Scenario: la base nascosta da un nome locale
- **WHEN** un metodo di `B(A)` dichiara `var any A := x` (un'istanza di un'altra classe con `f()`) e chiama `A.f()`
- **THEN** viene chiamato `f` di quell'istanza, non la versione della base

### Requirement: Fuori da un metodo derivato X.m resta l'accesso alla classe
`X.m` SHALL compilarsi come oggi (lettura del nome `X`, poi `LOADX m`) nel modulo, nelle func del
modulo, negli inizializzatori degli attributi e nei metodi di una classe che non ha `X` scritto fra le
basi (anche quando `X` è un antenato non diretto). Il p-code di questi casi SHALL restare identico.

#### Scenario: antenato non diretto
- **WHEN** in un metodo di `ddd(derivata, d2)` viene chiamato `base.p(1)`, con `base` base di `derivata`
- **THEN** l'esecuzione fallisce come oggi per un accesso alla classe (`calling unbound method ...`)

#### Scenario: programmi esistenti
- **WHEN** si compilano i fixture esistenti
- **THEN** il p-code è identico a quello prodotto prima della modifica

### Requirement: Errori della chiamata qualificata
Con la base indicata, se la base non definisce il nome SHALL essere l'errore `inherited: <m>.X does not
define q`, se il nome è un attributo `inherited: x is not a method`; gli errori SHALL essere sulla riga
della chiamata.

#### Scenario: la base non lo definisce
- **WHEN** un metodo di `B(A)` chiama `A.q()` e `A` non ha `q`
- **THEN** l'esecuzione fallisce con `inherited: <modulo>.A does not define q`

#### Scenario: attributo
- **WHEN** `A` ha `var int x` e un metodo di `B(A)` legge `A.x`
- **THEN** l'esecuzione fallisce con `inherited: x is not a method`
