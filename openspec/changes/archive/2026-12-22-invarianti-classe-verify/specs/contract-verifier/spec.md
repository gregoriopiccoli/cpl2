## ADDED Requirements

### Requirement: L'invariante di classe alla fine di un metodo
Nell'unità di un metodo non `local` di una classe non generica del modulo con invarianti (propri o
ereditati), esclusi `Init` e le funzioni nascoste, `verify` SHALL dare alla fine del corpo l'obbligo
`invariant of C`, vero quando gli invarianti valgono su `this`; la condizione SHALL essere valutata
eseguendo le funzioni nascoste `invariant.<k>` con `this` legato.

#### Scenario: un metodo che rompe l'invariante
- **WHEN** una classe `C` con `var int! x := 1` e `invariant x > 0` ha `proc rompi()` con `x := 0`
- **THEN** il rapporto contiene `invariant of C refuted`, e l'interprete con il controesempio si ferma con `rompi: the invariant of line 3 of m.C is false`

#### Scenario: un metodo che lo conserva
- **WHEN** la stessa classe ha `proc raddoppia()` con `pre x < 1000` e `x := x * 2`
- **THEN** con `--all` l'obbligo `invariant of C` del metodo è `proved assuming attributes`

### Requirement: L'invariante di classe dopo la costruzione
`verify` SHALL dare l'obbligo `invariant of C` alla fine dell'unità `C.Init` e, per una classe senza
`Init` con valori iniziali tutti letterali, alla riga di `C()`; con inizializzatori che eseguono codice
l'obbligo SHALL essere `not proved` o `proved`, mai `refuted`.

#### Scenario: valori iniziali che violano l'invariante
- **WHEN** una classe `D` senza `Init` ha `var int! x := 0` e `invariant x > 0`, e una proc esegue `var D d := D()`
- **THEN** il rapporto contiene `invariant of D refuted` sulla riga della costruzione

### Requirement: L'invariante di classe dopo una scrittura da fuori
Una scrittura `o.x := v` su un'istanza di una classe con invarianti, fatta fuori dai metodi di `o`,
SHALL dare l'obbligo `invariant of C` sulla riga della scrittura, con il valore scritto.

#### Scenario: una scrittura che rompe l'invariante
- **WHEN** una proc esegue `var C c := C()` e `c.x := -1`
- **THEN** il rapporto contiene `invariant of C refuted`

### Requirement: L'invariante di classe come ipotesi segnalata
All'ingresso di un metodo (esclusi `Init` e le funzioni nascoste) `verify` SHALL assumere l'invariante
su `this`, e su un'istanza letta fuori dai suoi metodi SHALL assumerlo alla prima lettura di un suo
attributo; un obbligo che vale solo grazie a queste ipotesi SHALL essere `proved assuming attributes`.

#### Scenario: un overflow escluso dall'invariante
- **WHEN** una classe con `var int! saldo := 0`, `invariant saldo >= 0 and saldo <= 1000000` ha `proc versa(int! n)` con `pre 0 < n and n <= 1000` e `saldo := saldo + n`
- **THEN** con `--all` l'obbligo `overflow` di `saldo + n` è `proved assuming attributes`
