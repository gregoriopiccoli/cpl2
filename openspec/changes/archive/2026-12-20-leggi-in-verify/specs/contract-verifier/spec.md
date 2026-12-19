## ADDED Requirements

### Requirement: Le chiamate di una func pura sono una funzione degli argomenti
`verify` SHALL modellare una chiamata risolta di una func pura del modulo con risultato `int`, `int!`,
`bool` o `bool!` come un'applicazione di una funzione degli argomenti (e, se un parametro non e' `int`
o `bool`, dello stato, che cambia a ogni effetto), cosi' che due chiamate con gli stessi argomenti
nello stesso stato abbiano lo stesso risultato. Non e' un'ipotesi: l'esito resta `proved`.

#### Scenario: due chiamate uguali
- **WHEN** il modulo ha `func int sq(int x) pure` con `result := x * x` e `func int g(int y)` con `assert sq(y) = sq(y)`, e si esegue `verify --all`
- **THEN** la riga dell'`assert` e' `assert proved`

#### Scenario: uno stato cambiato
- **WHEN** il modulo ha la classe `C` con `var int v`, `func int leggi(C c) pure` con `result := c.v`, e `proc p(C! c)` con `var int a := leggi(c)`, `c.v := c.v + 1`, `assert a = leggi(c)`
- **THEN** l'`assert` non e' `proved`

### Requirement: Le chiamate di un'astratta pura sono una funzione dell'implementazione e degli argomenti
La chiamata di un valore di tipo astratto puro del modulo (con risultato `int`/`bool`) SHALL essere
modellata come un'applicazione della funzione dell'astratta con l'implementazione come primo
argomento: la stessa implementazione con gli stessi argomenti da' lo stesso risultato.

#### Scenario: la stessa implementazione due volte
- **WHEN** il modulo ha `func int distanza(int a, int b) pure abstract` e `func int g(distanza d, int x)` con `assert d(x, 1) = d(x, 1)`, e si esegue `verify --all`
- **THEN** la riga dell'`assert` e' `assert proved`

### Requirement: Le leggi a una riga sono ipotesi segnalate
`verify` SHALL usare come ipotesi le leggi a una riga delle func pure e delle astratte pure del
modulo, istanziate sulle applicazioni del loro soggetto che compaiono nell'unita'. Un obbligo SHALL
essere provato prima senza le leggi; se non e' dimostrato e lo e' con le leggi, l'esito SHALL essere
`proved assuming laws`.

#### Scenario: la simmetria di un'astratta
- **WHEN** il modulo ha `func int distanza(int a, int b) pure abstract`, `law distanza.simmetria(int a, int b) distanza(a, b) = distanza(b, a)` e `func int g(distanza d, int! x, int! y)` con `assert d(x, y) = d(y, x)`, e si esegue `verify --all`
- **THEN** la riga dell'`assert` e' `assert proved assuming laws`

#### Scenario: senza la legge
- **WHEN** lo stesso modulo non ha la legge
- **THEN** l'`assert` e' `not proved`

#### Scenario: un argomento fuori dal tipo della legge
- **WHEN** nello stesso modulo con la legge `g` dichiara `int x` (senza `!`)
- **THEN** l'`assert` e' `not proved`, con un controesempio in cui `x` e' nil: la legge, sui soli `int`, non copre `nil`

### Requirement: Il riepilogo conta le leggi usate
Senza `--all` le righe `proved assuming laws` SHALL restare nascoste come le `proved`; il
controesempio di un obbligo non dimostrato in un'unita' con ipotesi di legge SHALL venire dalla query
con le leggi. Il riepilogo SHALL contare i `proved assuming laws` fra i `proved` e, quando ce n'e' almeno uno,
aggiungere ` (<l> assuming laws)` dopo `<p> proved`; senza leggi usate SHALL restare quello di
oggi. Il codice di uscita SHALL dipendere solo dai `refuted`.

#### Scenario: un riepilogo con una legge
- **WHEN** l'unico obbligo di un programma e' l'`assert` della simmetria dello scenario precedente
- **THEN** l'ultima riga e' `verify: 1 proved (1 assuming laws), 0 refuted, 0 not proved` e il codice di uscita e' 0
