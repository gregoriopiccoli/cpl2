## ADDED Requirements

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
