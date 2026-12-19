# generic-value-parameters Specification

## Purpose
Fissa i parametri valore dei generici di cpl2 (`class [T, int dim] vector`, `func [int n] f()`):
un valore che fa parte dell'istanziazione, controllato a runtime, letto nel corpo come una costante
e dedotto dall'inferenza con il controllo che coincida fra gli argomenti.

## Requirements

### Requirement: Un parametro valore fa parte dell'istanziazione
Un parametro valore SHALL avere un valore per ogni istanziazione, uguale per tutte le sue istanze:
`vector[int,10]` è una classe le cui istanze vedono `dim` uguale a `10`. Le istanziazioni con
valori diversi SHALL essere classi (o func) diverse.

#### Scenario: due dimensioni, due classi
- **WHEN** si esegue un programma con `class [T, int dim] vector`, `func int Quanti()`, `result := dim`, `end`, `end`, poi `? vector[int,10]().Quanti(), " ", vector[int,20]().Quanti()` e `? (vector[int,10]() is vector[int,20])`
- **THEN** stampa `10 20` e poi `false`

#### Scenario: con -c una dimensione sbagliata è rifiutata
- **WHEN** si esegue con `-c` un programma con `class [T, int dim] vector`, `end` e `var vector[int,10] v := vector[int,20]()`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr un errore di tipo su `v`

### Requirement: Tipi ammessi per un parametro valore
Il tipo di un parametro valore SHALL essere `int`, `str`, `bool`, `date`, `datetime`, `clocktime`
o un enum, oppure un loro `T!`, un'unione di soli tipi ammessi o un tipo `with` il cui tipo di base è
ammesso. Ogni altro tipo SHALL essere un errore a runtime alla dichiarazione del template, sulla sua
riga e prima che il nome sia dichiarato: `class m.v: float cannot be the type of a value parameter`.

#### Scenario: float rifiutato
- **WHEN** si esegue un programma con `class [float x] v`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `class m.v: float cannot be the type of a value parameter`

#### Scenario: contenitore rifiutato in una func
- **WHEN** si esegue un programma con `func [array[int] a] int f()`, `result := 0`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `func m.f: array[int] cannot be the type of a value parameter`

#### Scenario: enum, stringa e data ammessi
- **WHEN** si esegue un programma con `enum colore rosso, verde`, `class [colore c, str s, date d] v`, `end`, `? v[colore.rosso, "a", #2026-12-16#]`
- **THEN** stampa `<class m.v[colore.rosso, "a", 2026-12-16]>`

### Requirement: L'argomento di un parametro valore è un valore del suo tipo
All'istanziazione l'argomento di un parametro valore SHALL appartenere al tipo dichiarato con le
regole di `is`: `nil` non appartiene a `int`, nessuna promozione, e il predicato di un tipo `with`
gira sempre, anche senza `-c`. Altrimenti SHALL essere l'errore a runtime
`class m.vector: <valore> is not a valid value for int dim` (`func`, `proc` per le funzioni).

#### Scenario: un tipo al posto del valore
- **WHEN** si esegue un programma con `class [T, int dim] vector`, `end`, `? vector[int, str]`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `class m.vector: str is not a valid value for int dim`

#### Scenario: un valore del tipo sbagliato
- **WHEN** si esegue un programma con `class [T, int dim] vector`, `end`, `? vector[int, "dieci"]`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `class m.vector: "dieci" is not a valid value for int dim`

#### Scenario: il predicato with
- **WHEN** si esegue un programma con `type int with this>0 positivo`, `class [T, positivo dim] vector`, `end`, `? vector[int, 3]`, `? vector[int, 0]`
- **THEN** stampa `<class m.vector[int, 3]>` e poi l'esecuzione termina con codice d'uscita 1 e su stderr `class m.vector: 0 is not a valid value for int with(...) dim` (un alias è trasparente: si stampa il tipo)

#### Scenario: un valore al posto di un tipo
- **WHEN** si esegue un programma con `class [T, int dim] vector`, `end`, `? vector[10, 10]`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `class m.vector: 10 is not a type`

### Requirement: Argomenti scritti come nome o come letterale
L'argomento di un parametro valore SHALL potersi scrivere, in un tipo e in un'espressione, come un
nome (variabile, costante, parametro) o come un letterale intero (anche negativo), stringa, `true`,
`false` o data. Le istanziazioni scritte in un'espressione SHALL accettare anche un valore come
primo argomento (`f[10]()`, `f[10, int]`).

#### Scenario: nome e letterale danno la stessa classe
- **WHEN** si esegue un programma con `class [T, int dim] vector`, `end`, `const int n := 10`, `? (vector[int, n]() is vector[int, 10])`
- **THEN** stampa `true`

#### Scenario: letterale negativo e func con il solo valore
- **WHEN** si esegue un programma con `func [int n] int doppio()`, `result := 2*n`, `end`, `? doppio[-4]()`, `? doppio[21]()`
- **THEN** stampa `-8` e poi `42`

#### Scenario: tipo di una variabile con un letterale
- **WHEN** si esegue un programma con `class [T, int dim] vector`, `end`, `var vector[int, 3] v := vector[int, 3]()`, `? v`
- **THEN** stampa `<instance of m.vector[int, 3]>`

### Requirement: Identità e nome delle istanziazioni con valori
Due istanziazioni dello stesso template SHALL essere la stessa classe (o func) quando i tipi
coincidono come oggi e ogni valore è uguale al corrispondente (stesso tipo e `=` vero).
L'istanziazione SHALL stampare i valori come li stampa `?`, una stringa fra virgolette doppie.

#### Scenario: cache con il valore
- **WHEN** si esegue un programma con `class [T, int dim] vector`, `end`, `var int k := 5`, `? (vector[int, k]() is vector[int, 5])`, `? vector[str, k]`
- **THEN** stampa `true` e poi `<class m.vector[str, 5]>`

#### Scenario: template stampato
- **WHEN** si esegue un programma con `class [T, int dim] vector`, `end`, `? vector`
- **THEN** stampa `<generic class m.vector[T, int dim]>`

### Requirement: Il parametro valore nel corpo è una costante
Nel corpo di una classe istanziata (attributi, inizializzatori, metodi) e di una func, proc o metodo
istanziato, un parametro valore SHALL valere il suo argomento, anche quando un nome del modulo o un
campo ha lo stesso nome; nei metodi di una classe generica è quello della classe in cui il metodo è
scritto, come per i parametri di tipo. Nella classe istanziata SHALL essere un membro costante,
leggibile sulla classe e sulle istanze e incluso in `Dict`.

#### Scenario: membro della classe istanziata
- **WHEN** si esegue un programma con `class [T, int dim] vector`, `end`, `? vector[int, 7].dim`, `? vector[int, 7]().dim`
- **THEN** stampa `7` e poi `7`

#### Scenario: Init e Slice leggono dim
- **WHEN** si esegue l'esempio di `deptypes.cpl` corretto (`values.Len`, `v1 := vector[int,10]()`), con `v1[1] := 10`, `? v1[1], " ", v1[0]` e poi `? v1[10]`
- **THEN** stampa `10 nil` e poi l'esecuzione termina con codice d'uscita 1 e su stderr una riga che termina con `Out of bounds`

#### Scenario: un nome del modulo con lo stesso nome
- **WHEN** si esegue un programma con `var int n := 99`, `func [int n] int f()`, `result := n`, `end`, `? f[3]()`
- **THEN** stampa `3`

### Requirement: Un parametro valore non si assegna né si ridichiara
Nel corpo di un generico, assegnare un parametro valore SHALL essere l'errore di compilazione
`'n' is a constant and cannot be assigned`, e dichiarare un `var`, un parametro o una variabile di
ciclo con il suo nome l'errore di compilazione `'n' is a value parameter and cannot be declared`;
entrambi contano nel codice d'uscita del compilatore.

#### Scenario: assegnazione
- **WHEN** si compila `func [int n] int f()`, `n := 3`, `result := n`, `end`
- **THEN** il compilatore scrive `'n' is a constant and cannot be assigned` e il codice d'uscita è 1

#### Scenario: dichiarazione
- **WHEN** si compila `proc [int n] p()`, `var int n := 3`, `end`
- **THEN** il compilatore scrive `'n' is a value parameter and cannot be declared` e il codice d'uscita è 1

### Requirement: L'inferenza deduce i parametri valore
Chiamando un generico senza argomenti, un parametro valore SHALL essere dedotto dagli argomenti
che sono istanze di una classe istanziata scritta nel tipo di un parametro (`vector[T,n] a`): il
valore del membro corrispondente. Un parametro valore che nessun argomento determina SHALL essere
`cannot infer n of proc m.p: give its type arguments`.

#### Scenario: n dedotto
- **WHEN** si esegue un programma con `class [T, int dim] vector`, `end`, `proc [T, int n] p(vector[T,n] a)`, `? n`, `end`, `p(vector[int,4]())`
- **THEN** stampa `4`

#### Scenario: n dedotto da un metodo
- **WHEN** si esegue un programma con `class [T, int dim] vector`, `end`, `class C`, `func [T, int n] int quanti(vector[T,n] v)`, `result := n`, `end`, `end`, `? C().quanti(vector[int,4]())`
- **THEN** stampa `4` (la firma di un metodo istanziato vede i nomi del modulo, capability `generic-methods`)

#### Scenario: nessuna informazione
- **WHEN** si esegue un programma con `func [int n] int f(int x)`, `result := n`, `end`, `? f(1)`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `cannot infer n of func m.f: give its type arguments`

### Requirement: I valori dedotti devono coincidere
Se più argomenti danno un valore allo stesso parametro valore, i valori SHALL essere uguali (stesso
tipo e `=`), senza allargamenti; altrimenti la chiamata SHALL fallire, anche senza `-c`, con
`cannot infer n of proc m.p: 10 and 20`, prima di istanziare.

#### Scenario: stessa dimensione
- **WHEN** si esegue un programma con `class [T, int dim] vector`, `end`, `proc [T, int n] p(vector[T,n] a, vector[T,n] b)`, `? n`, `end`, `p(vector[int,10](), vector[int,10]())`
- **THEN** stampa `10`

#### Scenario: dimensioni diverse
- **WHEN** nello stesso programma si chiama `p(vector[int,10](), vector[int,20]())`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `cannot infer n of proc m.p: 10 and 20`

#### Scenario: forma esplicita con -c
- **WHEN** nello stesso programma si chiama, con `-c`, `p[int,10](vector[int,10](), vector[int,20]())`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr un errore di tipo sul parametro `b`

### Requirement: Ridefinizione di un metodo con parametri valore
Alla fine di una classe, un metodo generico che ridefinisce quello di una base diretta SHALL avere,
in ogni posizione, lo stesso genere di parametro (tipo o valore) e, per un parametro valore, un tipo
uguale (sottotipo nei due sensi); altrimenti `class m.B: p has a value parameter n in m.A but not in
m.B` o `class m.B: the value parameter n of p is int in m.A but str in m.B`.

#### Scenario: genere diverso
- **WHEN** si esegue un programma con `class A`, `proc [int n] p()`, `end`, `end`, `class B(A)`, `proc [T] p()`, `end`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `class m.B: p has a value parameter n in m.A but not in m.B`

#### Scenario: tipo diverso
- **WHEN** si esegue un programma con `class A`, `proc [int n] p()`, `end`, `end`, `class B(A)`, `proc [str n] p()`, `end`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `class m.B: the value parameter n of p is int in m.A but str in m.B`

### Requirement: Nessun costo per le chiamate
Un programma senza parametri valore SHALL eseguire le stesse istruzioni per chiamata di prima della
change (callgrind su `fib(22)` e su un ciclo di chiamate di metodi); tutto il lavoro nuovo SHALL
stare nella dichiarazione del template, nell'istanziazione e nell'inferenza.

#### Scenario: misura
- **WHEN** si misura con callgrind `fib(22)` e un ciclo di chiamate di metodo prima e dopo la change
- **THEN** l'`Ir` per chiamata è lo stesso, o la differenza è spiegata dal disassemblato
