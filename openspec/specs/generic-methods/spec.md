# generic-methods Specification

## Purpose
Semantica dei metodi generici di cpl2: una func o proc con parametri di tipo dichiarata in una classe
è un template membro della classe, che si istanzia con argomenti di tipo espliciti in metodi veri,
legati all'istanza da cui si leggono.

## Requirements

### Requirement: Un metodo generico è un template membro della classe
Una func o proc con parametri di tipo dichiarata nel corpo di una classe, anche generica, SHALL legare
il suo nome, come membro costante della classe, a un template. Alla dichiarazione firma e corpo SHALL
non essere eseguiti. Il template SHALL stamparsi `<generic func <classe>.<nome>[<parametri>]>`
(`<generic proc ...>` per una proc), con la classe nella forma qualificata.

#### Scenario: dichiarazione e stampa
- **WHEN** nel modulo `m` si esegue `class C`, `func [U] U m(U x)`, `result := x`, `end`, `end`, `? C.m, " ", C().m`
- **THEN** stampa `<generic func m.C.m[U]> <generic func m.C.m[U]>`

#### Scenario: in una classe generica
- **WHEN** nel modulo `m` si esegue `class [T] B`, `proc [U] p()`, `end`, `end`, `? B[int].p`
- **THEN** stampa `<generic proc m.B[int].p[U]>`

#### Scenario: il nome è costante
- **WHEN** si compila `class C`, `func [U] int m()`, `result := 0`, `end`, `proc q()`, `m := 1`, `end`, `end`
- **THEN** il compilatore segnala che `m` è una costante e termina con codice d'uscita diverso da 0

### Requirement: L'istanziazione si lega all'istanza
`o.m[A1, ..., An]` su un'istanza `o` SHALL produrre il metodo istanziato legato a `o`: si chiama come
ogni metodo e `this` è `o`. Le istanziazioni SHALL essere in cache nel template, con argomenti
confrontati come per le func generiche, e condivise dalle istanze della classe. `C.m[A]` letto dalla
classe SHALL dare il metodo non legato.

#### Scenario: chiamata su un'istanza
- **WHEN** si esegue `class C`, `var int k := 5`, `func [U] U m(U x)`, `? k`, `result := x`, `end`, `end`, `var C c := C()`, `? c.m[str]("a")`
- **THEN** stampa `5` e poi `a`

#### Scenario: stampa dell'istanziazione legata
- **WHEN** nel modulo `m` con la `C` di sopra si esegue `? C().m[int]`
- **THEN** stampa `<methf int m.C.m[int](int x) -- pcode>`

#### Scenario: metodo non legato
- **WHEN** nel modulo `m` con la `C` di sopra si esegue `? C.m[int]`
- **THEN** stampa `<unbound methf int m.C.m[int](int x) -- pcode>`

#### Scenario: la firma usa l'argomento
- **WHEN** con `-c`, con `class C`, `proc [U] metti(U x)`, `end`, `end`, si esegue `C().metti[int]("a")`
- **THEN** l'esecuzione si ferma con un errore di tipo sul parametro `x`

### Requirement: Il parametro di tipo di un metodo è lessicale
Nel corpo e nella firma di un metodo istanziato, un parametro di tipo del metodo SHALL valere il suo
argomento, anche quando l'istanza ha un campo con lo stesso nome. In una classe generica i parametri
della classe e quelli del metodo SHALL valere ciascuno il proprio argomento; un parametro del metodo
con lo stesso nome di uno della classe SHALL nasconderlo nel metodo. Un parametro di tipo SHALL non
essere assegnabile né ridichiarabile (errore di compilazione).

#### Scenario: un campo con lo stesso nome
- **WHEN** si esegue `class C`, `var str U := "campo"`, `func [U] bool m(any v)`, `result := (v is U)`, `end`, `end`, `? C().m[int](1), " ", C().U`
- **THEN** stampa `true campo`

#### Scenario: parametri della classe e del metodo
- **WHEN** si esegue `class [T] B`, `proc [U] m()`, `? T, " ", U`, `end`, `end`, `B[int]().m[str]()`
- **THEN** stampa `int str`

#### Scenario: U non si assegna
- **WHEN** si compila `class C`, `proc [U] p()`, `U := 1`, `end`, `end`
- **THEN** il compilatore segnala che `U` è una costante e termina con codice d'uscita diverso da 0

### Requirement: La firma di un metodo istanziato vede la classe e il modulo
Un metodo generico si istanzia anche dopo la fine della classe (`ENDCLASS`): i nomi nei tipi dei suoi
parametri e del risultato e nei default SHALL essere cercati fra i parametri di tipo del metodo, poi
fra i membri della classe (parametri della classe generica, enum della classe) e poi fra i nomi del
modulo in cui la classe è dichiarata (classi, alias `type`, enum, classi generiche), come nella firma
di un metodo normale. Lo stesso vale con l'inferenza.

#### Scenario: classe e alias del modulo nella firma
- **WHEN** si esegue `class punto`, `end`, `type int intero`, `class C`, `proc [U] m(punto p, U x)`, `? p, " ", x`, `end`, `func [U] intero q(U x)`, `result := 3`, `end`, `end`, `C().m(punto(), 1)`, `? C().q[str]("a")`
- **THEN** stampa `<instance of m.punto> 1` e poi `3`

#### Scenario: enum della classe e parametro della classe generica
- **WHEN** si esegue `class punto`, `end`, `class C`, `enum colore rosso, verde`, `proc [U] col(colore c, U x)`, `? c`, `end`, `end`, `C().col(C.colore.verde, 1)`, poi `class [T] G`, `proc [U] w(T a, punto p, U x)`, `? a, " ", x`, `end`, `end`, `G[int]().w(5, punto(), "s")`
- **THEN** stampa `colore.verde` e poi `5 s`

#### Scenario: un metodo deduce un parametro valore
- **WHEN** si esegue `class [T, int dim] vettore`, `end`, `class C`, `func [T, int n] int quanti(vettore[T,n] v)`, `result := n`, `end`, `end`, `? C().quanti(vettore[int,4]())`
- **THEN** stampa `4`

### Requirement: Nel corpo la ricorsione passa dall'istanza
In un metodo il nome di un metodo generico senza argomenti di tipo SHALL essere il template legato a
`this`: `m[U](x)` SHALL chiamare la versione di `m` della classe dell'istanza (una derivata può
ridefinirla), `m(x)` SHALL fare lo stesso con gli argomenti di tipo inferiti (capability
`generic-inference`).

#### Scenario: ricorsione con gli argomenti
- **WHEN** si esegue `class C`, `func [U] int conta(array[U] a, int i)`, `if i >= a.Len`, `result := 0`, `else`, `result := 1 + conta[U](a, i + 1)`, `end`, `end`, `end`, `? C().conta[int]([1, 2, 3], 0)`
- **THEN** stampa `3`

#### Scenario: dispatch dinamico
- **WHEN** si esegue `class A`, `func [U] str chi()`, `result := "A"`, `end`, `func [U] str usa()`, `result := chi[U]()`, `end`, `end`, `class B(A)`, `func [U] str chi()`, `result := "B"`, `end`, `end`, `? B().usa[int]()`
- **THEN** stampa `B`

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

### Requirement: Ridefinizione e conflitti
Alla fine di una classe (`ENDCLASS`) SHALL essere un errore:
- un metodo generico ridefinito da un metodo non generico, o il contrario: `class <C>: <m> is generic
  in <A> but not in <B>`;
- `Init`, `Slice`, `Storeslice`, `get_X` o `set_X` generici: `class <C>: <nome> cannot be generic`.

Un template ereditato da due basi SHALL seguire le regole dei metodi: lo stesso template arrivato per
due strade va bene, due template diversi vanno ridefiniti.

#### Scenario: generico ridefinito come normale
- **WHEN** si esegue il modulo `m` con `class A`, `func [U] int f()`, `result := 0`, `end`, `end`, `class B(A)`, `func int f()`, `result := 1`, `end`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `class m.B: f is generic in m.A but not in m.B`

#### Scenario: Init generico
- **WHEN** si esegue il modulo `m` con `class C`, `proc [U] Init()`, `end`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `class m.C: Init cannot be generic`

#### Scenario: due basi con template diversi
- **WHEN** si esegue il modulo `m` con `class A`, `proc [U] p()`, `end`, `end`, `class B`, `proc [U] p()`, `end`, `end`, `class D(A, B)`, `end`
- **THEN** su stderr `class m.D: method 'p' inherited from m.A and m.B must be redefined in the class`

### Requirement: Errori di istanziazione dei metodi
Gli errori di istanziazione SHALL essere quelli delle func generiche con il nome qualificato dalla
classe: numero di argomenti, argomento che non è un tipo, vincolo violato, e quelli dell'inferenza
(`cannot infer U of func <classe>.<m>: ...`). Argomenti di tipo a un metodo non
generico SHALL dare `func <classe>.<m> is not generic`.

#### Scenario: template chiamato
- **WHEN** nel modulo `m` con `class C`, `func [U] U m(U x)`, `result := x`, `end`, `end` si esegue `? C().m(nil)`
- **THEN** su stderr `cannot infer U of func m.C.m: give its type arguments`

#### Scenario: vincolo violato
- **WHEN** nel modulo `m` con `class ord`, `end`, `class C`, `proc [U<ord>] p()`, `end`, `end` si esegue `C().p[int]()`
- **THEN** su stderr `proc m.C.p: int does not satisfy the constraint m.ord of U`

#### Scenario: metodo non generico
- **WHEN** nel modulo `m` con `class C`, `proc q()`, `end`, `end` si esegue `C().q[int]()`
- **THEN** su stderr `proc m.C.q is not generic`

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
