## ADDED Requirements

### Requirement: I contratti dei blocchi begin sono obblighi
Nell'unità che contiene un blocco `begin` (la funzione o il codice del modulo), ogni `pre` del blocco
SHALL essere un obbligo `pre` nel punto in cui si entra nel blocco, e ogni `post` del blocco un
obbligo `post` all'uscita dal blocco, con `old.x` uguale al valore di `x` all'ingresso del blocco.
Dopo un obbligo il percorso SHALL proseguire assumendolo vero, come per gli altri obblighi.

#### Scenario: pre del blocco confutato
- **WHEN** si verifica un modulo con `var int! n := 0`, `begin`, `pre n > 0`, `? n`, `end`
- **THEN** il rapporto contiene `<modulo>:<riga del pre>: pre refuted`

#### Scenario: post del blocco dimostrato
- **WHEN** si verifica `func int f(int! a)` con `pre a < 100` e corpo `var int! b := a`, `begin`, `post b = old.b + 1`, `b := b + 1`, `end`, `result := b`
- **THEN** l'obbligo `post` del blocco è `proved`

#### Scenario: il pre del blocco come ipotesi dopo
- **WHEN** si verifica `func bool f(int a)` con corpo `begin`, `pre a <> nil`, `end`, `result := a < 3`
- **THEN** l'obbligo `pre` del blocco è `refuted` con `counterexample: a = nil` e l'obbligo `operand` di `a < 3` è `proved`

### Requirement: I contratti dei blocchi non sono testa o coda della funzione
I `pre` e i `post` di un blocco `begin` SHALL NOT far parte della testa (i `pre` usati come `pre of f`
alle chiamate) né della coda (i `post` usati come ipotesi dopo le chiamate) della funzione che lo
contiene, e SHALL NOT essere ipotesi all'ingresso della funzione.

#### Scenario: un blocco nel corpo di una funzione chiamata
- **WHEN** `func int g(int! a)` ha `pre a > 0`, `post result > 0` e nel corpo un `begin` con `pre a > 5`, e il modulo esegue `var int! gg := g(6)`
- **THEN** il rapporto contiene `pre of g proved` e nella funzione `g` l'obbligo `pre` del blocco è `refuted` con `counterexample: a = <n>` e `n` tra 1 e 5

#### Scenario: post della funzione dopo un blocco con post
- **WHEN** `func int h(int! a)` ha `post result = a` e nel corpo un `begin` con `post true`, poi `result := a`, e il modulo esegue `var int! m := h(3)` e `assert m = 3`
- **THEN** l'`assert` è `proved`
