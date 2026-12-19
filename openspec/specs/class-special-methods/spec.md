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
