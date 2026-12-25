## ADDED Requirements

### Requirement: Gli effetti di un for each su un generatore

Un `for each` su un valore che puo' essere un generatore SHALL avere, a ogni giro, gli effetti di una chiamata sconosciuta. Su array, dict, tuple ed enum noti SHALL non averne.

#### Scenario: valore di tipo any
- **WHEN** una proc assegna 1 a una variabile di modulo, scorre un parametro `any` e poi asserisce che la variabile vale 1
- **THEN** l'`assert` non e' `proved`

### Requirement: Le variabili dopo yield

Dopo `yield` SHALL essere sconosciuti le variabili del modulo e il contenuto degli oggetti; le variabili locali di tipo semplice SHALL restare note.

#### Scenario: variabile locale
- **WHEN** un generatore esegue `i := 3`, `yield i`, `assert i = 3`
- **THEN** l'`assert` e' `proved`

### Requirement: La chiamata di un generatore

La chiamata risolta di un generatore SHALL dare gli obblighi `pre of f` e un valore non `nil` di tipo `generator[T]`; `yield` SHALL dare l'obbligo `type of yield`.

#### Scenario: pre di un generatore
- **WHEN** `f` ha `pre n > 0` e una proc chiama `f(0)`
- **THEN** `pre of f refuted`

### Requirement: Il tipo with della variabile di un for each

Nel corpo di un `for each`, `verify` SHALL usare come ipotesi il predicato del tipo `with` dichiarato per la variabile.

#### Scenario: elementi pari
- **WHEN** `pari` e' `int! with this mod 2 = 0` e in `for each pari v in a` c'e' `assert v mod 2 = 0`
- **THEN** l'`assert` e' `proved`

### Requirement: Next su un generatore finito

`g.Next()` su un valore certamente generatore SHALL dare l'obbligo `pre of generator.Next`: il generatore ha un altro elemento.

#### Scenario: dopo Eof
- **WHEN** `? g.Next()` e' il corpo di `while not g.Eof()`
- **THEN** l'obbligo e' `proved`

#### Scenario: dopo Close
- **WHEN** una proc crea un generatore, chiama `g.Close()` e poi `g.Next()`
- **THEN** l'obbligo e' `refuted`

#### Scenario: generatore che non finisce
- **WHEN** il corpo di `pari` e' un `while true` e una proc esegue `var generator[int]! g := pari()`, `? g.Next()`
- **THEN** l'obbligo e' `proved`
