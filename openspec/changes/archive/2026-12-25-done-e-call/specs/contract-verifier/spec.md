## ADDED Requirements

### Requirement: verify risolve la chiamata di un'istanza esatta

Su un'istanza di classe esatta con `Call`, `i(args)` SHALL dare gli obblighi di `i.Call(args)`. Se la classe esatta non ha `Call`, la chiamata SHALL essere un obbligo `refuted`.

#### Scenario: pre di Call
- **WHEN** `Call(int! n)` ha `pre n > 0` e il programma esegue `var C c := C()` e `c(0)`
- **THEN** c'e' `pre of C.Call refuted`

### Requirement: verify tiene conto dei Done automatici

Se un modulo letto ha una classe con `Done`, le variabili del modulo che quel `Done` puo' modificare SHALL essere sconosciute all'inizio di ogni riga e dopo ogni chiamata. Se `Done` puo' modificare
oggetti diversi da `this`, SHALL esserlo anche il contenuto degli oggetti.

#### Scenario: variabile modificata da Done
- **WHEN** `Done` esegue `vivi := vivi - 1` e una proc esegue `vivi := 3` e alla riga dopo `assert vivi = 3`
- **THEN** l'`assert` non e' `proved`

#### Scenario: Done che tocca solo this
- **WHEN** l'unica classe con `Done` vi scrive solo i propri attributi
- **THEN** l'`assert` dello scenario precedente e' `proved`

### Requirement: verify non risolve una chiamata a Done

Dopo `o.Done()` i `post` di `Done` non SHALL diventare ipotesi, perche' il corpo potrebbe essere gia' stato eseguito.

#### Scenario: seconda chiamata
- **WHEN** `Done` ha un `post` sul valore di una variabile, che il programma cambia fra due `o.Done()`
- **THEN** un `assert` di quel `post` dopo la seconda chiamata non e' `proved`
