# generic-classes Specification

## Purpose
Semantica delle classi generiche di cpl2: una classe con parametri di tipo è un template che si
istanzia con argomenti di tipo in classi vere, ognuna con i suoi parametri legati, usabili come tipi,
basi e costruttori.

## Requirements

### Requirement: Una classe generica è un template
`class [T1, ..., Tn] nome` SHALL dichiarare `nome` come costante il cui valore è un template, senza
eseguire il corpo della classe. Il template si stampa `<generic class m.nome[T1, ..., Tn]>`.

#### Scenario: il corpo non gira alla dichiarazione
- **WHEN** si esegue `class [T] mia(T)`, `end`, `? mia` (la base `T` non è valutata finché non si istanzia)
- **THEN** stampa `<generic class m.mia[T]>` e l'esecuzione termina con codice d'uscita 0

#### Scenario: il nome è costante
- **WHEN** si compila `class [T] mia`, `end`, `mia := 1`
- **THEN** il compilatore segnala `'mia' is a constant and cannot be assigned` e termina con codice d'uscita 1

#### Scenario: il nome è costante anche da un altro modulo
- **WHEN** il modulo `gm` dichiara `class [T] mia`, `end`, e un programma con `import gm` esegue `gm.mia := 1` dentro un `try` con `catch (error e)` che stampa `e.Message()`
- **THEN** stampa `mia: a constant cannot be assigned`

### Requirement: Istanziazione
`nome[A1, ..., An]`, con un tipo per ogni parametro, SHALL dare una classe che si stampa `<class
m.nome[A1, ..., An]>` (gli argomenti come li stampa la stampa dei tipi; una classe con il suo nome
qualificato). Il corpo gira la prima volta che quella istanziazione è chiesta.

#### Scenario: istanziazione come tipo e costruzione
- **WHEN** si esegue con `-c` `class [T] mia`, `var T x`, `proc Init(T v)`, `x := v`, `end`, `end`, `var mia[int] m := mia[int](3)`, `? m.x, " ", m, " ", mia[int]`
- **THEN** stampa `3 <instance of m.mia[int]> <class m.mia[int]>`

#### Scenario: un errore del corpo compare all'istanziazione
- **WHEN** si esegue `class [T] mia(T)`, `end`, `? "dichiarata"`, poi `? mia[int]` in un `try` che stampa riga e messaggio
- **THEN** stampa `dichiarata`, poi la riga di `class [T] mia(T)` e `class m.mia[int]: int is not a class`

### Requirement: Identità delle istanziazioni
Due istanziazioni dello stesso template con argomenti uguali (ogni argomento sottotipo dell'altro, nei
due sensi) SHALL essere la stessa classe. Istanziazioni con argomenti diversi SHALL essere classi
diverse, senza relazione di sottotipo fra loro.

#### Scenario: argomenti strutturalmente uguali
- **WHEN** si esegue `class [T] mia`, `end`, `var mia[array[int]] a := mia[array[int]]()`, `? (a is mia[array[int]])`
- **THEN** stampa `true`

#### Scenario: nessuna varianza
- **WHEN** si esegue `class [T] mia`, `end`, `var any a := mia[int]()`, `? (a is mia[any]), " ", (a is mia[int])`
- **THEN** stampa `false true`

### Requirement: Parametri di tipo nel corpo
Nella classe istanziata ogni parametro di tipo SHALL valere il suo argomento ovunque nel corpo: tipi
degli attributi, dei parametri e dei risultati dei metodi, basi, conformità. Valgono le regole dei tipi:
promozione, marcatura dei contenitori, controllo con `-c`.

#### Scenario: promozione dal parametro di tipo
- **WHEN** si esegue `class [T] cella`, `var T v`, `proc Init(T x)`, `v := x`, `end`, `end`, `? cella[float](2).v`
- **THEN** stampa `2.0`

#### Scenario: controllo con -c
- **WHEN** si esegue con `-c` la stessa classe e `cella[int]("a")` dentro un `try` che stampa il messaggio dell'errore
- **THEN** il messaggio è quello del controllo del parametro `x` contro `int`

#### Scenario: contenitore marcato
- **WHEN** si esegue con `-c` `class [T] pila`, `var array[T] el := []`, `proc metti(T x)`, `el.Append(x)`, `end`, `end`, `var pila[int] p := pila[int]()`, poi `p.el.Append("z")` in un `try` che stampa il messaggio
- **THEN** stampa `array[int]: value z is not compatible with type int`

### Requirement: Il parametro di tipo è un membro costante
Ogni parametro di tipo SHALL essere un membro costante della classe istanziata, leggibile da fuori
sulla classe e sulle istanze e incluso in `Dict`. Assegnarlo è un errore.

#### Scenario: lettura da fuori
- **WHEN** si esegue `class [K, V] coppia`, `end`, `var any c := coppia[str, int]()`, `? c.K, " ", c.V, " ", coppia[str, int].V`
- **THEN** stampa `str int int`

#### Scenario: assegnazione
- **WHEN** si compila `class [T] mia`, `proc p()`, `T := 1`, `end`, `end`
- **THEN** il compilatore segnala `'T' is a constant and cannot be assigned`

### Requirement: Il parametro di tipo nei metodi è lessicale
Nel corpo di un metodo e negli inizializzatori degli attributi di una classe generica, un parametro di
tipo SHALL valere l'argomento dell'istanziazione **di quella classe** presente nella gerarchia
dell'istanza, anche quando l'istanza è di una classe derivata che ha un parametro con lo stesso nome o
più basi generiche.

#### Scenario: derivata con un T diverso
- **WHEN** si esegue `class [T] mia`, `func any tipo()`, `result := T`, `end`, `end`, `class [T] D(mia[str])`, `end`, `? D[int]().tipo(), " ", D[int]().T`
- **THEN** stampa `str int`

#### Scenario: due basi generiche
- **WHEN** `class [T] A` ha `func any ta()` che ritorna `T`, `class [T] B` ha `func any tb()` che ritorna `T`, e si esegue `class C(A[int], B[str])`, `end`, `var C c := C()`, `? c.ta(), " ", c.tb()`
- **THEN** stampa `int str`

#### Scenario: variabile locale del tipo del parametro
- **WHEN** un metodo di `class [T] mia` dichiara `var T y := 1` e si chiama su `mia[float]()`, stampando `y`
- **THEN** stampa `1.0`

### Requirement: Ereditarietà da un'istanziazione
Una classe SHALL poter derivare da un'istanziazione o dichiararne la conformità, anche usando i propri
parametri di tipo negli argomenti. Una classe non generica eredita i parametri di tipo delle basi come
membri costanti. Parametri di tipo con lo stesso nome ereditati da più basi, o propri e ereditati, non
sono un conflitto: vale il proprio, poi la prima base.

#### Scenario: generica da generica
- **WHEN** si esegue `class [T] mia`, `var T x`, `end`, `class [T] figlia(mia[T])`, `end`, `var figlia[int] f := figlia[int]()`, `? (f is mia[int]), " ", f.T`
- **THEN** stampa `true int`

#### Scenario: classe normale da un'istanziazione
- **WHEN** si esegue `class [T] mia`, `end`, `class C(mia[str])`, `end`, `? C().T, " ", (C() is mia[str])`
- **THEN** stampa `str true`

### Requirement: inherited nelle classi generiche
`inherited(...)`, `inherited.m(...)` e la chiamata qualificata `X.m(...)` scritti in un metodo di una
classe generica SHALL comportarsi come in una classe normale, sulla classe istanziata della
gerarchia dell'istanza.

#### Scenario: inherited in una generica derivata
- **WHEN** `class [T] base` ha `func str nome()` che ritorna `"base"`, `class [T] der(base[T])` ridefinisce `nome` con `result := "der/" + inherited()`, e si esegue `? der[int]().nome()`
- **THEN** stampa `der/base`

### Requirement: Istanziazione nelle espressioni
In un'espressione SHALL istanziare: `nome[X]` con `X` un'espressione che vale un tipo, `nome[k]` con
`k` un tipo che comincia con una parola riservata (`int`, `str`, `bool`, `float`, `date`,
`clocktime`, `datetime`, `any`, `?`, `array[...]`, `dict[...]`, `tuple[...]`), e le forme con più
argomenti separati da virgole. Unioni, `!`, `with` e firme si passano attraverso un alias `type`.

#### Scenario: argomento parola riservata
- **WHEN** si esegue `class [T] mia`, `end`, `? mia[int]`, `? mia[array[str]]`
- **THEN** stampa `<class m.mia[int]>` e `<class m.mia[array[str]]>`

#### Scenario: argomento classe e più argomenti
- **WHEN** si esegue `class punto`, `end`, `class [K, V] coppia`, `end`, `? coppia[punto, int]`, `? coppia[int, punto]`
- **THEN** stampa `<class m.coppia[m.punto, int]>` e `<class m.coppia[int, m.punto]>`

#### Scenario: unione con un alias
- **WHEN** si esegue `class [T] mia`, `end`, `type mia[int|str] mis`, `? mis`
- **THEN** stampa `<class m.mia[int|str]>`

#### Scenario: classe dentro un tipo composto
- **WHEN** si esegue `class punto`, `end`, `class [T] mia`, `end`, `? mia[array[punto]]`
- **THEN** stampa `<class m.mia[array[m.punto]]>`: nel nome dell'istanziazione e nei messaggi dei generici una classe si scrive `m.punto` anche dentro unioni, `T!`, contenitori, tuple e firme

### Requirement: Vincoli dei parametri di tipo
Un parametro con vincolo `T<V1, ..., Vk>` SHALL accettare solo argomenti che sono sottotipi di ogni
`Vi` (la relazione `S <= T` fra tipi dichiarati). I vincoli si valutano alla dichiarazione del
template; il controllo si ripete a ogni istanziazione, prima della cache, e non riguarda il corpo
(che non è controllato rispetto al vincolo). Un argomento che non li rispetta è un errore
all'istanziazione: `class m.mia: <A> does not satisfy the constraint <Vi> of T`.

#### Scenario: vincolo rispettato
- **WHEN** si esegue `class ordinabile`, `end`, `class numero(ordinabile)`, `end`, `class [T<ordinabile>] lista`, `end`, `? lista[numero]`
- **THEN** stampa `<class m.lista[m.numero]>`

#### Scenario: vincolo violato
- **WHEN** con le stesse classi si esegue `? lista[int]` dentro un `try` che stampa il messaggio
- **THEN** stampa `class m.lista: int does not satisfy the constraint m.ordinabile of T`

#### Scenario: il vincolo non controlla il corpo
- **WHEN** con `class numero(ordinabile)` che ha `func int extra()` (`result := 42`) si esegue `func [T<ordinabile>] int usa(T x)`, `result := x.extra()`, `end`, `? usa(numero())`, poi `? usa(ordinabile())`
- **THEN** stampa `42`, poi l'errore a runtime `name 'extra' not found in istance of class m.ordinabile`

### Requirement: Regole di sottotipo dei vincoli
Il controllo di un vincolo `Vi` SHALL usare queste regole: una classe lo rispetta se è `Vi`, ne
deriva anche indirettamente o vi è conforme (`<Vi>`); un tipo di base solo se è lo stesso tipo
(`int` non rispetta `float`); `any` solo se il vincolo è `any`.

#### Scenario: classe conforme e derivata indiretta
- **WHEN** con le stesse classi e `class intero(numero)`, `end`, `class conforme <ordinabile>`, `end` si esegue `? lista[intero]`, `? lista[conforme]`
- **THEN** stampa `<class m.lista[m.intero]>` e `<class m.lista[m.conforme]>`

#### Scenario: tipo di base
- **WHEN** si esegue `type float reale`, `class [T<reale>] r`, `end`, `? r[float]`, poi `? r[int]` dentro un `try` che stampa il messaggio
- **THEN** stampa `<class m.r[float]>` e `class m.r: int does not satisfy the constraint float of T`

### Requirement: Vincoli con tipi composti
Il controllo di un vincolo `Vi` su un tipo composto SHALL seguire queste regole: un'unione come
argomento rispetta `Vi` se ogni alternativa lo rispetta; con un vincolo unione basta
un'alternativa; con un vincolo `V!` l'argomento deve escludere `nil`; un tipo `with` conta per il
suo tipo base; contenitori covarianti e tuple posizione per posizione; un'istanziazione come ogni
classe, senza varianza.

#### Scenario: unione come argomento
- **WHEN** con le stesse classi e `class altro`, `end`, `type numero|altro na` si esegue `? lista[na]` dentro un `try` che stampa il messaggio
- **THEN** stampa `class m.lista: m.numero|m.altro does not satisfy the constraint m.ordinabile of T`

### Requirement: Template senza argomenti
Un template usato senza argomenti come base o conformità, chiamato, o usato come tipo da un controllo
(`-c`, `is`) SHALL essere l'errore a runtime `class m.mia is generic: give its type arguments`, sulla
riga dell'uso.

#### Scenario: chiamata senza argomenti
- **WHEN** si esegue `class [T] mia`, `end`, poi `mia()` in un `try` che stampa riga e messaggio
- **THEN** stampa la riga della chiamata e `class m.mia is generic: give its type arguments`

#### Scenario: base senza argomenti
- **WHEN** si esegue `class [T] mia`, `end`, `class C(mia)`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `class m.mia is generic: give its type arguments`

### Requirement: Argomenti di tipo sbagliati
Un'istanziazione SHALL fallire a runtime se il numero di argomenti è diverso da quello dei parametri
(`class m.mia takes 1 type arguments, got 2`), se un argomento non è un tipo (`class m.mia: 5 is not
a type`) o se la classe non è generica (`class m.C is not generic`).

#### Scenario: numero di argomenti sbagliato
- **WHEN** si esegue `class [T] mia`, `end`, poi `? mia[int, str]` in un `try` che stampa il messaggio
- **THEN** stampa `class m.mia takes 1 type arguments, got 2`

#### Scenario: argomento che non è un tipo
- **WHEN** si esegue `class [T] mia`, `end`, `var int k := 5`, poi `? mia[k]` in un `try` che stampa il messaggio
- **THEN** stampa `class m.mia: 5 is not a type`

#### Scenario: classe non generica con argomenti
- **WHEN** si esegue `class C`, `end`, `var C[int] x`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `class m.C is not generic`

### Requirement: Base non valida nel corpo istanziato
Una base o una classe di conformità che, valutata nel corpo di un'istanziazione, non è una classe
SHALL essere l'errore `class m.mia[int]: int is not a class`, sulla riga della dichiarazione della
classe.

#### Scenario: parametro usato come base
- **WHEN** si esegue `class [T] mia(T)`, `end`, poi `? mia[int]` in un `try` che stampa il messaggio
- **THEN** stampa `class m.mia[int]: int is not a class`

### Requirement: Classi istanziate ricorsive e fra moduli
Una istanziazione SHALL poter comparire nel corpo della stessa classe generica (anche con gli stessi
argomenti) senza ricorsione infinita, e un template di un altro modulo SHALL istanziarsi con i nomi
del modulo in cui è dichiarato.

#### Scenario: nodo ricorsivo
- **WHEN** si esegue con `-c` `class [T] nodo`, `var T v`, `var nodo[T] prossimo`, `end`, `var nodo[int] n := nodo[int]()`, `n.prossimo := nodo[int]()`, `? (n.prossimo is nodo[int])`
- **THEN** stampa `true`

#### Scenario: template importato
- **WHEN** il modulo `gm` dichiara `var str nome := "gm"` e `class [T] mia` con `func str da()` che ritorna `nome`, e un programma con una sua variabile `nome` fa `import gm`, `? gm.mia[int]().da()`
- **THEN** stampa `gm`

### Requirement: Nessun costo per le chiamate
Una chiamata di funzione o di metodo SHALL costare quanto prima della change: un programma senza
generici esegue le stesse istruzioni macchina per chiamata (misurate con callgrind su `fib(22)` e
su un ciclo di chiamate di metodo).

#### Scenario: callgrind invariato
- **WHEN** si misura `Ir` di `fib(22)` e di un ciclo di chiamate di metodo prima e dopo la change
- **THEN** il costo per chiamata è lo stesso

### Requirement: I vincoli si controllano alla dichiarazione
Alla dichiarazione di una classe generica un vincolo, anche come alternativa di un'unione o dentro un
`T!`, SHALL essere un errore a runtime sulla riga della dichiarazione, prima che il nome sia
dichiarato, quando è un template (`class <modulo>.<template> is generic: give its type arguments`),
un valore che non è un tipo (`class <modulo>.<nome>: <valore> is not a type`) o un tipo `with`
(`class <modulo>.<nome>: a with type cannot be a constraint`).

#### Scenario: template come vincolo
- **WHEN** si esegue il modulo `m` con `class [T] pila`, `end`, `class [T<pila>] lista`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:3: class m.pila is generic: give its type arguments`

#### Scenario: vincolo che non è un tipo
- **WHEN** si esegue il modulo `m` con `var int k := 3`, `class [T<k>] lista`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:2: class m.lista: 3 is not a type`

#### Scenario: vincolo with
- **WHEN** si esegue il modulo `m` con `class s`, `end`, `type s with this <> nil pieno`, `class [T<pieno>] lista`, `end`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:4: class m.lista: a with type cannot be a constraint`

#### Scenario: vincolo istanziato
- **WHEN** si esegue `class [T] pila`, `end`, `class pi(pila[int])`, `end`, `class [T<pila[int]>] lista`, `end`, `? lista[pi]`
- **THEN** stampa `<class m.lista[m.pi]>`

### Requirement: Al più un'istanziazione di ogni template in una gerarchia
Una classe SHALL avere nella sua gerarchia (basi e classi di cui dichiara la conformità) al più
un'istanziazione di ciascun template di classe generica; con due istanziazioni diverse la classe SHALL
fermarsi a `ENDCLASS` con `class <m>.<C> inherits two instantiations of the generic class <m>.<T>:
<prima> and <seconda>`. La stessa istanziazione raggiunta per due strade SHALL essere ammessa.

#### Scenario: due basi
- **WHEN** si esegue `class [T, int dim] v`, `end`, `class D(v[int,10], v[int,20])`, `end` nel modulo `m`
- **THEN** l'esecuzione si ferma alla riga 4 con `class m.D inherits two instantiations of the generic class m.v: m.v[int, 10] and m.v[int, 20]`

#### Scenario: base e conformità
- **WHEN** si esegue `class [T, int dim] v`, `end`, `class E(v[int,10]) <v[int,20]>`, `end` nel modulo `m`
- **THEN** l'esecuzione si ferma alla riga 4 con `class m.E inherits two instantiations of the generic class m.v: m.v[int, 10] and m.v[int, 20]`

#### Scenario: in un'istanziazione
- **WHEN** si esegue `class [U] doppia(vector[int,10], vector[U,10])`, `end`, poi `doppia[int]` e `doppia[str]` dentro un `try`
- **THEN** `doppia[int]` è una classe, `doppia[str]` dà `class m.doppia[str] inherits two instantiations of the generic class m.vector: m.vector[int, 10] and m.vector[str, 10]`
