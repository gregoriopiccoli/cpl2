# class-special-methods Specification

## Purpose

Definisce i metodi speciali di una classe: `Init` come costruttore, `Slice` e `Storeslice` come
lettura e scrittura indicizzata delle istanze, con la forma richiesta e gli errori.

## Requirements

### Requirement: Init e' il costruttore

Quando una classe ha un metodo `Init`, la chiamata della classe `C(<argomenti>)` SHALL creare
l'istanza, chiamare `Init` su di essa con gli argomenti dati, con le regole dei parametri di un
metodo (default, `nil` per i mancanti, check di tipo con `--typecheck`, promozione int -> float),
e SHALL avere come valore l'istanza. Il valore restituito da `Init` non conta.

#### Scenario: costruttore con un argomento
- **WHEN** `class C` ha `var int n` e `proc Init(int x)` che esegue `n := x`, e il programma esegue `var any c := C(5)` e `? c.n`
- **THEN** stampa `5`

#### Scenario: parametro con default
- **WHEN** `Init` e' `proc Init(int x := 7)` e il programma esegue `? C().n`
- **THEN** stampa `7`

#### Scenario: errore nel corpo di Init
- **WHEN** il corpo di `Init` esegue una divisione intera per zero alla riga 4 di `m.cpl`
- **THEN** l'esecuzione fallisce con `m:4: integer division by zero`

### Requirement: Il costruttore accetta i parametri per nome

Una chiamata della classe con parametri per nome SHALL passarli a `Init` con le regole dei
parametri per nome dei metodi, compresi i loro errori.

#### Scenario: per nome
- **WHEN** `Init` e' `proc Init(int a, int b)` che esegue `n := a - b`, e il programma esegue `? C(b:=1, a:=10).n`
- **THEN** stampa `9`

#### Scenario: nome sconosciuto
- **WHEN** il programma esegue `C(z:=1)` con lo stesso `Init`
- **THEN** l'esecuzione fallisce con `parameter 'z' not found calling Init`

### Requirement: Senza Init il costruttore non ha parametri

Una classe senza `Init` SHALL continuare a costruire l'istanza con `C()`. Una chiamata con almeno
un argomento, posizionale o per nome, SHALL fallire con `class <C>: without Init the constructor takes no parameters`, senza creare l'istanza. Qui e negli altri messaggi `<C>` e' il nome della classe
qualificato con il modulo, come negli altri errori di classe (`m.C` per la classe `C` di `m.cpl`).

#### Scenario: nessun argomento
- **WHEN** `class C` non ha `Init` e il programma esegue `? C()`
- **THEN** stampa l'istanza, come prima

#### Scenario: argomento senza Init
- **WHEN** `class C` di `m.cpl` non ha `Init` e il programma esegue `C(1)`
- **THEN** l'esecuzione fallisce con `class m.C: without Init the constructor takes no parameters` e il codice d'uscita e' 1

### Requirement: Slice legge un'istanza con l'indice

L'espressione `c[<indice>]` su un'istanza SHALL chiamare `c.Slice(<indice>)` e SHALL valere il suo
risultato. L'indice SHALL arrivare cosi' com'e', di qualunque tipo (anche una tupla).

#### Scenario: lettura
- **WHEN** `class V` ha `var array[int] a` e `func int Slice(int i)` che restituisce `a[i]`, e il programma esegue `? v[1]` con `a` uguale a `[10,20,30]`
- **THEN** stampa `20`

#### Scenario: indice tupla
- **WHEN** `Slice` e' `func any Slice(tuple[int,int] p)` e il programma esegue `? m[|1,2|]`
- **THEN** `Slice` riceve la tupla `|1,2|`

### Requirement: Storeslice scrive un'istanza con l'indice

L'assegnamento `c[<indice>] := <value>` su un'istanza SHALL chiamare
`c.Storeslice(<indice>, <value>)`.

#### Scenario: scrittura
- **WHEN** `class V` ha `proc Storeslice(int i, int x)` che esegue `a[i] := x`, e il programma esegue `v[0] := 5` e poi `? v[0]`
- **THEN** stampa `5`

### Requirement: Un'istanza senza il metodo non si indicizza

Su un'istanza la cui classe non ha `Slice`, `c[i]` SHALL fallire con `class <C>: Slice not defined`; senza `Storeslice`, `c[i] := v` SHALL fallire con `class <C>: Storeslice not defined`.
L'indicizzazione di array, dict e tuple non cambia.

#### Scenario: lettura senza Slice
- **WHEN** `class C` di `m.cpl` non ha `Slice` e il programma esegue `var any c := C()` e `? c[0]`
- **THEN** l'esecuzione fallisce con `class m.C: Slice not defined`

### Requirement: La forma dei metodi speciali si controlla alla chiusura della classe

Alla fine della definizione di una classe, compresi i membri ereditati, un membro di nome `Init`
SHALL essere una proc, un membro `Slice` SHALL essere una func con esattamente un parametro, un
membro `Storeslice` SHALL essere una proc con esattamente due parametri. Altrimenti la definizione
SHALL fallire con un errore a runtime: `class <C>: Init must be a proc`,
`class <C>: Slice must be a func with one parameter`,
`class <C>: Storeslice must be a proc with two parameters`.

#### Scenario: Init come func
- **WHEN** la classe `C` di `m.cpl` dichiara `func int Init()`
- **THEN** la definizione della classe fallisce con `class m.C: Init must be a proc`

#### Scenario: Slice con due parametri
- **WHEN** la classe `C` di `m.cpl` dichiara `func any Slice(int i, int j)`
- **THEN** la definizione della classe fallisce con `class m.C: Slice must be a func with one parameter`

#### Scenario: attributo con il nome di un metodo speciale
- **WHEN** la classe `C` di `m.cpl` dichiara `var int Init`
- **THEN** la definizione della classe fallisce con `class m.C: Init must be a proc`

### Requirement: I metodi speciali sono metodi normali

`Init`, `Slice` e `Storeslice` SHALL ereditarsi e ridefinirsi come gli altri metodi e SHALL poter
essere chiamati direttamente su un'istanza. Un'istanza costruita con `Init` SHALL stamparsi come
ogni altra istanza della sua classe.

#### Scenario: Init ereditato
- **WHEN** `class D(C)` non dichiara `Init` e `C` ha `proc Init(int x)`, e il programma esegue `? D(3).n`
- **THEN** stampa `3`

#### Scenario: chiamata diretta
- **WHEN** il programma esegue `var any c := C(1)`, poi `c.Init(2)` e `? c.n`
- **THEN** stampa `2`

#### Scenario: stampa dell'istanza
- **WHEN** la classe `C` del modulo `m` ha `Init` e il programma esegue `var any c := C(5)` e `? c`
- **THEN** stampa `<instance of m.C>`

### Requirement: Eq definisce l'uguaglianza di un'istanza
Quando l'operando sinistro di `=` e' un'istanza di una classe con un membro `Eq` (proprio o
ereditato) e il destro non e' `nil`, `a = b` SHALL chiamare `a.Eq(b)` e valere il suo risultato, e
`a <> b` SHALL valere `not a.Eq(b)`. Il parametro di `Eq` SHALL seguire le regole di ogni parametro
(adattamento, controllo con `--typecheck`).

#### Scenario: punti uguali per coordinate
- **WHEN** la classe `P` ha `var int x` e `func bool Eq(P o)` con `result := x = o.x`, e il programma esegue `var P a := P()`, `var P b := P()`, `a.x := 1`, `b.x := 1`, `? a = b, " ", a <> b`
- **THEN** stampa `true false`

#### Scenario: Eq ereditato
- **WHEN** `class Q(P)` non dichiara `Eq` e due istanze di `Q` hanno lo stesso `x`
- **THEN** `=` fra le due vale `true`

### Requirement: Gli errori di Eq
Un risultato di `Eq` che non e' un bool SHALL essere l'errore a runtime `Eq: the result is not a bool:
<valore>`. Un errore dentro `Eq` SHALL fermare il confronto con quell'errore, sulla riga di `Eq`.

#### Scenario: risultato non bool
- **WHEN** `Eq` restituisce `1` (dichiarata `func any Eq(any o)`) e il programma esegue `? a = b`
- **THEN** il programma si ferma con `Eq: the result is not a bool: 1`

### Requirement: Senza Eq l'uguaglianza di un'istanza e' l'identita'
Quando l'operando sinistro di `=` o `<>` e' un'istanza di una classe senza `Eq`, il confronto SHALL
essere per identita': `a = b` vale `true` solo se `b` e' la stessa istanza, per ogni valore di `b`, e
SHALL NOT essere un errore.

#### Scenario: la stessa istanza
- **WHEN** la classe `C` non ha `Eq` e il programma esegue `var C a := C()`, `var C b := C()`, `var C c := a`, `? a = c, " ", a = b, " ", a <> b, " ", a = 1`
- **THEN** stampa `true false true false`

### Requirement: La forma di Eq si controlla alla chiusura della classe
Alla fine della definizione di una classe, compresi i membri ereditati, un membro di nome `Eq` SHALL
essere una func con esattamente un parametro e SHALL NOT essere generico, altrimenti la definizione
SHALL fallire con `class <C>: Eq must be a func with one parameter` o `class <C>: Eq cannot be
generic`. `Eq` SHALL NOT dover essere `pure`.

#### Scenario: Eq come proc
- **WHEN** la classe `C` di `m.cpl` dichiara `proc Eq(any o)`
- **THEN** la definizione della classe fallisce con `class m.C: Eq must be a func with one parameter`

#### Scenario: Eq con due parametri
- **WHEN** la classe `C` di `m.cpl` dichiara `func bool Eq(any a, any b)`
- **THEN** la definizione della classe fallisce con `class m.C: Eq must be a func with one parameter`

#### Scenario: Eq chiamato direttamente
- **WHEN** la classe `P` ha `Eq` e il programma esegue `? a.Eq(b)`
- **THEN** stampa lo stesso valore di `? a = b`

### Requirement: Clone copia un'istanza
`o.Clone()` SHALL restituire una nuova istanza della classe di `o` con gli attributi copiati in
profondita' (le regole della copia profonda di `array-methods`). La copia SHALL NOT eseguire `Init`
ne' gli inizializzatori degli attributi, e SHALL essere indipendente: modificarla non cambia
l'originale e viceversa.

#### Scenario: copia indipendente
- **WHEN** la classe `P` ha `var int x := 1` e `var array[int] v := [1]`, e il programma esegue `var P a := P()`, `var P b := a.Clone()`, `b.x := 5`, `b.v.Append(2)`, `? a.x, " ", a.v, " ", b.x, " ", b.v`
- **THEN** stampa `1 [1] 5 [1,2]`

#### Scenario: Init non si esegue
- **WHEN** la classe `C` ha `proc Init()` con `? "init"` e il programma esegue `var C a := C()` e `var C b := a.Clone()`
- **THEN** `init` e' stampato una volta sola

### Requirement: Una classe puo' definire Clone
Se la classe di `o` (o una sua base) definisce il metodo speciale `Clone`, `o.Clone()` SHALL chiamare
quel metodo, e la copia profonda di un contenitore che contiene `o` SHALL usarlo per copiare `o`. In
una copia profonda il risultato SHALL essere un'istanza della classe di `o` o di una derivata,
altrimenti l'errore `Clone: the result is not an instance of <m>.<C>`; `o.Clone()` scritto
direttamente e' una chiamata normale e non controlla il risultato.

#### Scenario: un Clone proprio
- **WHEN** la classe `T` ha `var int id := 0` e `func T Clone()` con `result := T()`, `result.id := id + 100`, e il programma esegue `var T a := T()`, `? a.Clone().id, " ", [a].Clone()[0].id`
- **THEN** stampa `100 100`

#### Scenario: risultato di un'altra classe
- **WHEN** la classe `T` ha `func any Clone()` con `result := 5` e il programma esegue `? [T()].Clone()`
- **THEN** l'esecuzione si ferma con `Clone: the result is not an instance of m.T`

### Requirement: La forma di Clone si controlla alla chiusura della classe
Un membro `Clone` (proprio o ereditato) SHALL essere una `func` senza parametri e non generica,
altrimenti la definizione della classe SHALL fallire con `class <m>.<C>: Clone must be a func with no
parameters` o `class <m>.<C>: Clone cannot be generic`.

#### Scenario: Clone con un parametro
- **WHEN** la classe `C` di `m` dichiara `func C Clone(int n)`
- **THEN** la definizione fallisce con `class m.C: Clone must be a func with no parameters`

### Requirement: La copia di default e gli invarianti
Senza un `Clone` definito, dopo la copia di default SHALL essere controllati gli invarianti della
classe sulla copia, come dopo una costruzione (`Clone: the invariant of line <n> of <m>.<C> is
false`). `v.Dict` di un'istanza senza `Clone` SHALL NOT elencare `Clone`, e la copia di default SHALL
essere raggiungibile solo con il punto (`o.Clone()`, `this.Clone()`), non con il nome nudo in un
metodo.

#### Scenario: copia di un'istanza non valida
- **WHEN** la classe `C` ha `var int n := 0`, `invariant n >= 0` alla riga 3 e `proc rompi()` con `n := -1`, `var C x := this.Clone()`, `n := 0`, e il programma esegue `C().rompi()`
- **THEN** l'esecuzione si ferma con `Clone: the invariant of line 3 of m.C is false`

### Requirement: Multislice legge un'istanza con piu' indici
`c[e1, ..., en]` (n >= 2) con `c` istanza SHALL chiamare `c.Multislice(e1, ..., en)` e valere il suo
risultato; senza il metodo l'errore e' `class <m>.<C>: Multislice not defined`. Gli indici sono
argomenti posizionali: numero, default, variadici e tipi seguono le regole delle chiamate.

#### Scenario: una matrice
- **WHEN** la classe `M` ha `var array[int] v := [1, 2, 3, 4]` e `func int Multislice(int i, int j)` con `result := v[i * 2 + j]`, e il programma esegue `? M()[1, 0]`
- **THEN** stampa `3`

#### Scenario: senza Multislice
- **WHEN** la classe `C` di `m` non ha `Multislice` e il programma esegue `? C()[1, 2]`
- **THEN** l'esecuzione si ferma con `class m.C: Multislice not defined`

### Requirement: Multistoreslice scrive un'istanza con piu' indici
`c[e1, ..., en] := v` con `c` istanza SHALL chiamare `c.Multistoreslice(v, e1, ..., en)` (il valore per
primo); senza il metodo l'errore e' `class <m>.<C>: Multistoreslice not defined`.

#### Scenario: indici variadici
- **WHEN** la classe `T` ha `var array[int] ultimo := []` e `proc Multistoreslice(int v, int idx ...)` con `ultimo := idx`, `ultimo.Append(v)`, e il programma esegue `var T t := T()`, `t[1, 2, 3] := 9`, `? t.ultimo`
- **THEN** stampa `[1,2,3,9]`

### Requirement: La forma di Multislice e Multistoreslice si controlla alla chiusura della classe
`Multislice` SHALL essere una `func` e `Multistoreslice` una `proc` con almeno due parametri, entrambi
non generici, altrimenti la definizione della classe SHALL fallire con `class <m>.<C>: Multislice
must be a func`, `class <m>.<C>: Multistoreslice must be a proc with at least two parameters` o
`... cannot be generic`.

#### Scenario: Multistoreslice con un solo parametro
- **WHEN** la classe `C` di `m` dichiara `proc Multistoreslice(any v)`
- **THEN** la definizione fallisce con `class m.C: Multistoreslice must be a proc with at least two parameters`

### Requirement: Print definisce il testo di un'istanza

Se la classe, o una sua base, definisce `Print`, il suo risultato SHALL essere il testo dell'istanza per `?`, `??`, `Str`, le chiavi dei dict, i
messaggi scritti dal programma e la stampa di un contenitore che la contiene. Senza, il testo SHALL restare `<instance of <modulo>.<Classe>>`.

#### Scenario: da sola e in un array
- **WHEN** `punto` ha `func str Print() pure` che restituisce `"punto 1"` e si esegue `? p, " ", [p]`
- **THEN** stampa `punto 1 [punto 1]`

#### Scenario: messaggi dell'interprete
- **WHEN** con `-c` si assegna `p` a una variabile `int`
- **THEN** il messaggio contiene `<instance of m.punto>`

### Requirement: La forma di Print si controlla alla chiusura della classe

`Print` SHALL essere una func senza parametri, non generica e `pure`; altrimenti la dichiarazione della classe fallisce. Un risultato che non e' una
`str` SHALL essere l'errore `Print: the result is not a str`.

#### Scenario: non pura
- **WHEN** la classe `C` del modulo `m` dichiara `func str Print()` senza `pure`
- **THEN** l'errore e' `class m.C: Print must be pure`

#### Scenario: un parametro
- **WHEN** `C` dichiara `func str Print(int n) pure`
- **THEN** l'errore e' `class m.C: Print must be a func with no parameters`

### Requirement: Un'istanza che si sta gia' stampando

Un'istanza raggiunta di nuovo mentre il suo `Print` e' in corso SHALL stamparsi `<instance of <modulo>.<Classe>>`.

#### Scenario: Str(this) dentro Print
- **WHEN** `Print` restituisce `"[" + Str(this) + "]"`
- **THEN** `? p` stampa `[<instance of m.punto>]`

### Requirement: Call esegue la chiamata di un'istanza

Se la classe di `i` ha un metodo `Call`, `i(args)` SHALL essere `i.Call(args)`, con le stesse regole per default, nomi, `@`, variadici e spread. Il valore SHALL essere quello di `Call`.

#### Scenario: func con stato
- **WHEN** `Call(int! passo := 1)` aumenta un attributo che parte da 0 e lo restituisce, e si esegue `? c(), " ", c(passo := 5)`
- **THEN** viene stampato `1 6`

#### Scenario: ridefinizione
- **WHEN** una classe derivata ridefinisce `Call` e si chiama una sua istanza
- **THEN** viene eseguita la versione della derivata

### Requirement: Un'istanza senza Call non si chiama

Chiamare un'istanza la cui classe non ha `Call` SHALL essere l'errore `class <m>.C: Call not defined`.

#### Scenario: classe senza Call
- **WHEN** `i` e' un'istanza di `m.C`, senza `Call`, e si esegue `i(1)`
- **THEN** l'errore e' `class m.C: Call not defined`

### Requirement: La forma di Call si controlla alla chiusura della classe

`Call` SHALL essere una func o una proc non generica; altrimenti la chiusura della classe SHALL fallire con `class <m>.C: Call must be a func or a proc` o `class <m>.C: Call cannot be generic`.

#### Scenario: attributo
- **WHEN** una classe `C` del modulo `m` dichiara `var int Call`
- **THEN** l'errore e' `class m.C: Call must be a func or a proc`
