# class-invariants Specification

## Purpose
Definisce l'invariante di classe: un predicato sullo stato di un'istanza che vale fra una chiamata e
l'altra, controllato ai confini pubblici dell'istanza.

## Requirements

### Requirement: Dichiarare un invariante di classe
Nel corpo di una classe, fuori dai metodi, `invariant <cond>` e `invariant <cond> : <msg>` SHALL
dichiarare un invariante della classe. La condizione SHALL vedere `this`, gli attributi, i metodi e i
nomi del modulo come il corpo di un metodo, e SHALL essere un contesto puro: chiamare una funzione
non `pure` e' l'errore `<f> is not pure`. Una classe puo' avere piu' invarianti; valgono tutti, in
ordine di testo.

#### Scenario: un invariante che vale
- **WHEN** la classe `Conto` ha `var int saldo := 0`, `invariant saldo >= 0` e `proc versa(int n)` con `saldo := saldo + n`, e il programma esegue `var Conto c := Conto()`, `c.versa(5)`, `? c.saldo`
- **THEN** stampa `5`, senza errori

#### Scenario: una chiamata non pura
- **WHEN** la condizione di un invariante chiama una func non `pure` `f`
- **THEN** il primo controllo dell'invariante si ferma con `f is not pure`

### Requirement: L'invariante si controlla dopo la costruzione
Costruire un'istanza (`C(args)`) SHALL controllare gli invarianti della classe dopo gli
inizializzatori degli attributi e dopo `Init`. Un invariante falso SHALL essere un errore a runtime
sulla riga della costruzione.

#### Scenario: costruzione che viola l'invariante
- **WHEN** la classe `C` di `m.cpl` ha `var int n := -1` e `invariant n >= 0` alla riga 3, e il programma esegue `var C x := C()`
- **THEN** il programma si ferma con `C: the invariant of line 3 of m.C is false`

### Requirement: L'invariante si controlla all'uscita di una chiamata esterna
All'uscita normale di un metodo chiamato su un'istanza da codice che non e' un metodo in esecuzione
sulla stessa istanza (il modulo, una func, un metodo di un'altra istanza) l'interprete SHALL
controllare gli invarianti della classe dell'istanza. Le chiamate interne (`m()`, `this.m()`,
`inherited(...)` da un metodo della stessa istanza) SHALL NOT controllarli: dentro un metodo
l'invariante puo' essere falso per un tratto. Un metodo uscito con un'eccezione SHALL NOT
controllarli.

#### Scenario: un metodo che lascia l'istanza non valida
- **WHEN** `Conto` (modulo `m`, invariante alla riga 3) ha `proc preleva(int n)` con `saldo := saldo - n`, e il programma esegue `var Conto c := Conto()` e `c.preleva(5)`
- **THEN** il programma si ferma con `preleva: the invariant of line 3 of m.Conto is false`, sulla riga di `c.preleva(5)`

#### Scenario: falso per un tratto dentro un metodo
- **WHEN** un metodo `sposta(int n)` di `Conto` esegue `saldo := saldo - n`, poi chiama il metodo interno `aggiusta()` (che vede l'invariante falso senza errori) e infine `saldo := saldo + n`
- **THEN** `c.sposta(5)` dall'esterno non e' un errore

#### Scenario: il messaggio
- **WHEN** l'invariante e' `invariant saldo >= 0 : "saldo negativo"` e `c.preleva(5)` lo rende falso
- **THEN** il programma si ferma con `preleva: invariant: saldo negativo`

### Requirement: L'invariante si controlla dopo una scrittura esterna
Scrivere un attributo di un'istanza dall'esterno (`o.x := v` da codice che non e' un metodo in
esecuzione su `o`) SHALL controllare gli invarianti della classe di `o` dopo la scrittura, con il
messaggio `x: the invariant of line <n> of <m>.<C> is false`. Le scritture di un metodo sulla propria
istanza (`x := v`, `this.x := v`) SHALL NOT controllarli. Le classi senza invarianti SHALL NOT
pagare nessun controllo in piu'.

#### Scenario: scrittura dall'esterno
- **WHEN** il programma esegue `c.saldo := -1` su un `Conto` (invariante alla riga 3 di `m`)
- **THEN** il programma si ferma con `saldo: the invariant of line 3 of m.Conto is false`

### Requirement: Gli invarianti si ereditano
Una classe SHALL rispettare i propri invarianti e quelli delle sue basi (ogni classe una volta sola,
in un diamante), le basi prima. Una derivata SHALL NOT poter togliere un invariante di una base.

#### Scenario: invariante della base
- **WHEN** `class Risparmio(Conto)` non dichiara invarianti ed esegue un metodo proprio che rende `saldo` negativo, chiamato dall'esterno
- **THEN** il programma si ferma con l'errore dell'invariante di `Conto`

### Requirement: Il risultato dell'invariante
Una condizione che non e' un bool SHALL essere l'errore `invariant: the condition is not a bool:
<valore>`. Un invariante di classe SHALL NOT stare dentro un `with` di classe (`an invariant cannot
be inside a with`, errore di compilazione).

#### Scenario: condizione non bool
- **WHEN** la classe ha `invariant 1` e il programma la costruisce
- **THEN** il programma si ferma con `invariant: the condition is not a bool: 1`
