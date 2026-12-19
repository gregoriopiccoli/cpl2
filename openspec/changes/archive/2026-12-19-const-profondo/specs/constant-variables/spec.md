## REMOVED Requirements

### Requirement: Il const è superficiale
**Reason**: `const` diventa profondo (decisione del proprietario, 2026-12-19): il contenuto di un
valore costante non si modifica piu'.
**Migration**: un contenuto che deve cambiare si dichiara con `var`; un programma compilato con la
versione `0.0.2` del p-code mantiene il const superficiale (spec `pcode-format`).

## ADDED Requirements

### Requirement: Il const congela il valore
Dichiarare una costante (`const`, `var ... const`, un attributo costante) SHALL congelare il valore:
un array, un dict o un'istanza, e ricorsivamente gli elementi, i valori, gli attributi e gli elementi
delle tuple che contengono, diventano immutabili per sempre. Numeri, stringhe, bool, date, tuple
(gia' immutabili), funzioni, classi, tipi, moduli, enum e `File` SHALL restare come sono (le tuple
congelano il loro contenuto).

#### Scenario: modificare un array costante
- **WHEN** un programma esegue `const array[int] a := [1,2]` e poi `a[0] := 9`
- **THEN** il programma si ferma con `array: the value is constant and cannot be modified`

#### Scenario: un metodo built-in che modifica
- **WHEN** un programma esegue `const array[int] a := [1,2]` e poi `a.Append(3)`
- **THEN** il programma si ferma con `Append: the value is constant and cannot be modified`

#### Scenario: contenuto annidato
- **WHEN** un programma esegue `const any m := [[1], {"k": 2}]` e poi `m[0][0] := 5` (o `m[1]["k"] := 3`)
- **THEN** il programma si ferma con `array: the value is constant and cannot be modified` (o `dict: ...`)

#### Scenario: leggere resta permesso
- **WHEN** un programma esegue `const array[int] a := [1,2]` e `? a[0] + a.Len`
- **THEN** stampa `3`

### Requirement: Il congelamento vale per ogni alias
Il congelamento SHALL essere una proprieta' del valore, non del nome: ogni nome, parametro o
contenitore che porta lo stesso valore SHALL vederlo immutabile, anche se era stato preso prima della
dichiarazione costante. Il congelamento SHALL NOT essere reversibile.

#### Scenario: alias preso prima
- **WHEN** un programma esegue `var array[int] b := [1]`, `const array[int] c := b` e poi `b[0] := 2`
- **THEN** il programma si ferma con `array: the value is constant and cannot be modified`

#### Scenario: parametro
- **WHEN** una `proc azzera(array[int] v)` esegue `v[0] := 0` ed e' chiamata con un array costante
- **THEN** il programma si ferma con `array: the value is constant and cannot be modified`

### Requirement: Un'istanza costante non si modifica
Un'istanza congelata SHALL rifiutare ogni scrittura di un attributo, dall'esterno (`o.x := 1`) e dai
suoi metodi (`x := 1`, `this.x := 1`, anche attraverso `Storeslice` o un `set_X`), con l'errore
`x: the instance is constant and cannot be modified`. Leggere attributi e chiamare metodi che non
scrivono SHALL restare permesso.

#### Scenario: un metodo che scrive
- **WHEN** la classe `C` ha `var int n` e `proc incr()` con `n := n + 1`, e il programma esegue `const C k := C()` e `k.incr()`
- **THEN** il programma si ferma con `n: the instance is constant and cannot be modified`

#### Scenario: attributo costante di un altro oggetto
- **WHEN** la classe `D` ha l'attributo costante `const array[int] v := [1]` e un metodo esegue `v.Append(2)`
- **THEN** il metodo si ferma con `Append: the value is constant and cannot be modified`

### Requirement: Le scritture sui valori non costanti non pagano
Le scritture su array, dict e istanze non congelati SHALL costare al massimo un test in piu'; le
scritture sugli attributi di istanze non congelate SHALL NOT costare niente in piu' (callgrind su
`fib(22)`, un ciclo di metodi, un ciclo di `o.x :=` e uno di `a[i] :=`).

#### Scenario: misura
- **WHEN** si misurano con callgrind i quattro programmi prima e dopo la change
- **THEN** `fib(22)`, il ciclo di metodi e il ciclo di `o.x :=` hanno le stesse istruzioni per giro, il ciclo di `a[i] :=` al massimo un paio in piu' per scrittura
