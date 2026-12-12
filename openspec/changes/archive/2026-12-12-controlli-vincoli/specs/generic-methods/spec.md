# Spec Delta

## ADDED Requirements

### Requirement: Una ridefinizione può allargare i vincoli, non restringerli
Alla fine di una classe, per ogni parametro di un metodo generico che ridefinisce quello di una base
diretta (ciascuna, se più di una), ogni vincolo della ridefinizione SHALL essere un supertipo di un
vincolo della base; altrimenti `class <C>: the constraint <V> of <T> in <m> is narrower than in <A>`
(`<A>` definisce la versione della base). `inherited(x)` oltre il vincolo della base SHALL restare
l'errore a runtime di quel vincolo.

#### Scenario: vincolo più largo
- **WHEN** si esegue `class s`, `end`, `class s2(s)`, `end`, `class A`, `proc [U<s2>] p()`, `? "A"`, `end`, `end`, `class B(A)`, `proc [U<s>] p()`, `? "B"`, `end`, `end`, `var A x := B()`, `x.p[s2]()`
- **THEN** stampa `B`

#### Scenario: vincolo tolto
- **WHEN** si esegue `class s`, `end`, `class A`, `proc [U<s>] p()`, `end`, `end`, `class B(A)`, `proc [U] p()`, `? U`, `end`, `end`, `B().p[int]()`
- **THEN** stampa `int`

#### Scenario: vincolo più stretto
- **WHEN** si esegue il modulo `m` con `class s`, `end`, `class s2(s)`, `end`, `class A`, `proc [U<s>] p()`, `end`, `end`, `class B(A)`, `proc [U<s2>] p()`, `end`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `class m.B: the constraint m.s2 of U in p is narrower than in m.A`

#### Scenario: vincolo aggiunto
- **WHEN** si esegue il modulo `m` con `class s`, `end`, `class A`, `proc [U] p()`, `end`, `end`, `class B(A)`, `proc [U<s>] p()`, `end`, `end`
- **THEN** su stderr `class m.B: the constraint m.s of U in p is narrower than in m.A`

#### Scenario: inherited oltre il vincolo della base
- **WHEN** si esegue il modulo `m` con `class s`, `end`, `class x`, `end`, `class A`, `proc [U<s>] p()`, `end`, `end`, `class B(A)`, `proc [U] p()`, `inherited()`, `end`, `end`, `B().p[x]()`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `proc m.A.p: m.x does not satisfy the constraint m.s of U`

### Requirement: Una ridefinizione ha lo stesso numero di parametri di tipo
Alla fine di una classe, un metodo generico che ridefinisce quello di una base diretta SHALL avere lo
stesso numero di parametri di tipo, altrimenti `class <C>: <m> takes <n> type parameters in <A> but
<k> in <C>`.

#### Scenario: numero di parametri diverso
- **WHEN** si esegue il modulo `m` con `class A`, `proc [U] p()`, `end`, `end`, `class B(A)`, `proc [U, V] p()`, `end`, `end`
- **THEN** su stderr `class m.B: p takes 1 type parameters in m.A but 2 in m.B`

## MODIFIED Requirements

### Requirement: inherited nei metodi generici
In un metodo generico istanziato, `inherited(args)` SHALL chiamare la versione della base istanziata
con gli stessi argomenti di tipo dell'istanziazione corrente (le due versioni hanno lo stesso numero
di parametri di tipo, controllato alla fine della classe). `inherited.m[A](args)` e la chiamata
qualificata `X.m[A](args)` SHALL dare il template della base legato all'istanza.

#### Scenario: inherited con gli stessi argomenti
- **WHEN** si esegue `class A`, `func [U] str m(U x)`, `result := "A " + x`, `end`, `end`, `class B(A)`, `func [U] str m(U x)`, `result := "B " + inherited(x)`, `end`, `end`, `? B().m[str]("z")`
- **THEN** stampa `B A z`

#### Scenario: inherited esplicito e chiamata qualificata
- **WHEN** nella `B` di sopra un metodo esegue `result := inherited.m[str]("y") + " " + A.m[str]("w")`
- **THEN** il risultato è `A y A w`
