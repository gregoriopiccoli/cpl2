## ADDED Requirements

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
