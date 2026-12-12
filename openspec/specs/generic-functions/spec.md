# generic-functions Specification

## Purpose
Semantica delle func e proc generiche del modulo in cpl2: una func o proc con parametri di tipo è un
template che si istanzia con argomenti di tipo espliciti in func e proc vere, ognuna con i suoi
parametri di tipo legati nella firma e nel corpo.

## Requirements

### Requirement: Una func o proc generica del modulo è un template
Una func o proc dichiarata a livello di modulo con parametri di tipo (`func [T] T max(array[T] a)`,
`proc [T, U] p(T x, U y)`) SHALL legare il proprio nome, come costante, a un template. Alla
dichiarazione i tipi del risultato e dei parametri e i default SHALL non essere valutati e il corpo
SHALL non essere eseguito. Il template SHALL stamparsi `<generic func <modulo>.<nome>[<parametri>]>`
(`<generic proc ...>` per una proc), con i parametri separati da `, `.

#### Scenario: dichiarazione senza effetti
- **WHEN** si compila ed esegue il modulo `m` con `func [T] T primo(array[T] a)`, `result := a[0]`, `end`, `? primo`
- **THEN** stampa `<generic func m.primo[T]>` e l'esecuzione termina con codice d'uscita 0

#### Scenario: un tipo inesistente nella firma non ferma la dichiarazione
- **WHEN** si esegue un modulo con `proc [T] p(nonce x)`, `end`, `? "dopo"`
- **THEN** stampa `dopo`

#### Scenario: il nome è costante
- **WHEN** si compila un modulo con `func [T] T id(T x)`, `result := x`, `end`, `id := 1`
- **THEN** il compilatore segnala che `id` è una costante e termina con codice d'uscita diverso da 0

### Requirement: L'istanziazione esplicita produce una func o proc vera
`f[A1, ..., An]` con `f` template di func o proc SHALL produrre una func o proc in cui ogni parametro
di tipo vale l'argomento nella stessa posizione (tipi del risultato e dei parametri, default, corpo).
Le forme ammesse nelle espressioni SHALL essere quelle delle classi generiche (`f[int]`,
`f[array[str]]`, `f[punto]`, `f[int, punto]`). Il risultato SHALL essere un valore come le altre func
e si SHALL stampare con gli argomenti dopo il nome.

#### Scenario: chiamata di un'istanziazione
- **WHEN** si esegue un modulo con `func [T] T primo(array[T] a)`, `result := a[0]`, `end`, `? primo[int]([7, 8])`
- **THEN** stampa `7`

#### Scenario: stampa dell'istanziazione
- **WHEN** nel modulo `m` con la `primo` dello scenario precedente si esegue `? primo[str]`
- **THEN** stampa `<func str m.primo[str](array[str] a) -- pcode>`

#### Scenario: argomento classe ed esplicito per nome
- **WHEN** nel modulo `m` con `class punto`, `end` e `proc [T] mostra(T x)`, `? x`, `end` si esegue `mostra[punto](punto())`
- **THEN** stampa `<instance of m.punto>`

#### Scenario: l'istanziazione come valore
- **WHEN** con la `primo` di sopra si esegue `var (int: array[int]) g := primo[int]` e poi `? g([4])`
- **THEN** stampa `4`

#### Scenario: la firma usa l'argomento
- **WHEN** con `-c`, nel modulo `m` con `proc [T] metti(T x)`, `end`, si esegue `metti[int]("a")`
- **THEN** l'esecuzione si ferma con un errore di tipo sul parametro `x`

#### Scenario: promozione
- **WHEN** si esegue un modulo con `func [T] T id(T x)`, `result := x`, `end`, `? id[float](1)`
- **THEN** stampa `1.0`

### Requirement: Le istanziazioni sono in cache
Due istanziazioni dello stesso template con argomenti uguali (ognuno sottotipo dell'altro) SHALL
essere la stessa func o proc, e la dichiarazione SHALL essere eseguita una volta sola per ogni insieme
distinto di argomenti. Argomenti diversi SHALL dare func distinte.

#### Scenario: argomenti uguali per sottotipo
- **WHEN** nel modulo `m` con la `primo` di sopra si esegue `type int intero`, `? primo[int]`, `? primo[intero]`
- **THEN** stampa due volte `<func int m.primo[int](array[int] a) -- pcode>` (la seconda è l'istanziazione già in cache, con il nome della prima)

#### Scenario: istanziazioni diverse
- **WHEN** con la `primo` di sopra si esegue `? primo[int]` e `? primo[str]`
- **THEN** stampa `<func int m.primo[int](array[int] a) -- pcode>` e `<func str m.primo[str](array[str] a) -- pcode>`

### Requirement: I parametri di tipo nel corpo
Nel corpo di un'istanziazione e nelle espressioni della sua firma, un parametro di tipo SHALL valere
il suo argomento, anche quando un nome del modulo ha lo stesso nome. Un parametro di tipo SHALL non
essere assegnabile: un'assegnazione è un errore di compilazione.

#### Scenario: T nel corpo
- **WHEN** si esegue un modulo con `func [T] bool accetta(any v)`, `result := (v is T)`, `end`, `? accetta[int](1), " ", accetta[str](1)`
- **THEN** stampa `true false`

#### Scenario: var di tipo T
- **WHEN** con `-c` si esegue un modulo con `proc [T] p(any v)`, `var T x := v`, `? x`, `end`, `p[float](2)` e poi `p[int]("a")`
- **THEN** stampa `2.0` e poi l'esecuzione si ferma con un errore di tipo sulla variabile `x`

#### Scenario: T nasconde un nome del modulo
- **WHEN** si esegue un modulo con `var int T := 5`, `func [T] bool accetta(any v)`, `result := (v is T)`, `end`, `? accetta[str]("a")`
- **THEN** stampa `true`

#### Scenario: T non si assegna
- **WHEN** si compila un modulo con `proc [T] p()`, `T := int`, `end`
- **THEN** il compilatore segnala che `T` è una costante e termina con codice d'uscita diverso da 0

### Requirement: Nel corpo il nome della funzione è la stessa istanziazione
Nel corpo di un'istanziazione il nome della func o proc senza argomenti di tipo SHALL essere
l'istanziazione stessa, così una chiamata ricorsiva usa gli stessi argomenti di tipo.

#### Scenario: ricorsione
- **WHEN** si esegue un modulo con `func [T] int conta(array[T] a, int i)`, `if i >= a.Len`, `result := 0`, `else`, `result := 1 + conta(a, i + 1)`, `end`, `end`, `? conta[int]([1, 2, 3], 0)`
- **THEN** stampa `3`

### Requirement: I vincoli si controllano all'istanziazione
Un parametro con vincoli (`[T<ordinabile>]`) SHALL accettare solo argomenti che stanno in ogni tipo
del vincolo (sottotipo), con le regole della capability `generic-classes` (requisito "Vincoli dei
parametri di tipo"). Altrimenti l'istanziazione SHALL fallire con `func <modulo>.<nome>: <arg>
does not satisfy the constraint <vincolo> of <T>` (`proc ...` per una proc).

#### Scenario: vincolo violato
- **WHEN** si esegue il modulo `m` con `class ordinabile`, `end`, `func [T<ordinabile>] int f(T x)`, `result := 0`, `end`, `? f[int](1)`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `func m.f: int does not satisfy the constraint m.ordinabile of T`

#### Scenario: vincolo rispettato
- **WHEN** nel modulo dello scenario precedente con anche `class num(ordinabile)`, `end` si esegue `? f[num](num())`
- **THEN** stampa `0`

### Requirement: Errori di istanziazione
L'istanziazione SHALL fallire a runtime con un numero di argomenti sbagliato, un argomento che
non è un tipo, argomenti di tipo a una func o proc non generica, con i messaggi delle classi
generiche (`func`/`proc` al posto di `class`); senza argomenti di tipo SHALL valere
`generic-inference`. Se la firma fallisce, l'errore SHALL essere quello della dichiarazione e
l'istanziazione SHALL non restare in cache.

#### Scenario: template chiamato
- **WHEN** nel modulo `m` con la `primo` di sopra si esegue `? primo([])`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `cannot infer T of func m.primo: give its type arguments`

#### Scenario: argomenti in numero sbagliato
- **WHEN** nel modulo `m` con la `primo` di sopra si esegue `? primo[int, str]`
- **THEN** su stderr `func m.primo takes 1 type arguments, got 2`

#### Scenario: argomento che non è un tipo
- **WHEN** nel modulo `m` con `var int k := 5` e la `primo` di sopra si esegue `? primo[k]`
- **THEN** su stderr `func m.primo: 5 is not a type`

#### Scenario: func non generica
- **WHEN** nel modulo `m` con `func int f()`, `result := 1`, `end` si esegue `? f[int]`
- **THEN** su stderr `func m.f is not generic`

#### Scenario: tipo inesistente nella firma
- **WHEN** nel modulo `m` con `proc [T] p(nonce x)`, `end` si esegue `p[int](1)`
- **THEN** su stderr `nonce name not found`

### Requirement: Gli errori nel corpo si comportano come in una func normale
Una func o proc istanziata SHALL seguire tutte le regole delle func e proc: parametri per nome,
default, variadici, `@`, contratti, eccezioni. Gli errori di chiamata SHALL nominarla con i suoi
argomenti di tipo.

#### Scenario: parametro per nome sconosciuto
- **WHEN** nel modulo `m` con `proc [T] p(T x)`, `end` si esegue `p[int](y:=2)`
- **THEN** su stderr una riga che contiene `parameter 'y' not found calling p[int]`

#### Scenario: parametro per nome e pre
- **WHEN** si esegue un modulo con `func [T] T scegli(T a, T b, bool primo:=true)`, `pre a <> nil`, `if primo`, `result := a`, `else`, `result := b`, `end`, `end`, `? scegli[str]("x", "y", primo:=false)`
- **THEN** stampa `y`

### Requirement: Un template in un altro modulo
Un template importato SHALL istanziarsi nel modulo che lo dichiara: le sue istanziazioni vedono i nomi
di quel modulo e si stampano con il suo nome.

#### Scenario: istanziazione da un modulo importato
- **WHEN** il modulo `g` dichiara `func [T] T id(T x)`, `result := x`, `end` e un altro modulo esegue `import g` e `? g.id[int](3), " ", g.id[int]`
- **THEN** stampa `3 <func int g.id[int](int x) -- pcode>`

### Requirement: I vincoli delle funzioni si controllano alla dichiarazione
Alla dichiarazione di una func, una proc o un metodo generico ogni vincolo SHALL seguire le regole
dei vincoli delle classi generiche (un template, un valore che non è un tipo, un tipo `with`, anche
come alternativa di un'unione o dentro un `T!`), con `func` o `proc` e il nome della funzione nel
messaggio (qualificato dalla classe per un metodo); il nome SHALL non essere dichiarato.

#### Scenario: vincolo che non è un tipo
- **WHEN** si esegue il modulo `m` con `var int k := 3`, `proc [T<k>] f()`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:2: proc m.f: 3 is not a type`

#### Scenario: template come vincolo di un metodo
- **WHEN** si esegue il modulo `m` con `class [T] pila`, `end`, `class C`, `func [U<pila>] int g()`, `result := 0`, `end`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:4: class m.pila is generic: give its type arguments`

#### Scenario: with in un'unione
- **WHEN** si esegue il modulo `m` con `class s`, `end`, `type s with this <> nil pieno`, `type pieno|int misto`, `func [T<misto>] int f()`, `result := 0`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:5: func m.f: a with type cannot be a constraint`

#### Scenario: vincoli validi
- **WHEN** si esegue `class s`, `end`, `type s|int si`, `proc [T<s, si>] f()`, `? T`, `end`, `f[s]()`
- **THEN** stampa `<class m.s>`
