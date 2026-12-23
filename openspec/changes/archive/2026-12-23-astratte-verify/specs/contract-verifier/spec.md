## ADDED Requirements

### Requirement: La chiamata risolta di un'astratta e' un errore certo
Quando `verify` risolve una chiamata e il chiamato e' una func o proc astratta (dichiarata `abstract`,
senza corpo), SHALL dare sulla riga della chiamata l'obbligo `implementation of f`, `refuted` senza
solver, seguito da `  error: abstract function called`, il messaggio dell'interprete. Gli obblighi
sull'abbinamento e sui tipi degli argomenti SHALL venire prima, come nell'interprete.

#### Scenario: la chiamata per nome di una proc astratta
- **WHEN** il modulo dichiara `proc p() abstract` ed esegue `p()`
- **THEN** il rapporto contiene, sulla riga di `p()`, `implementation of p refuted` seguito da `  error: abstract function called`, e `verify` esce con 1

#### Scenario: una func astratta in un'espressione
- **WHEN** il modulo dichiara `func int f(int x) abstract` ed esegue `? f(2)`
- **THEN** il rapporto contiene `implementation of f refuted`

#### Scenario: gli argomenti prima dell'astratta
- **WHEN** il modulo dichiara `func int f(int x) abstract` ed esegue `? f(1, 2)`
- **THEN** il rapporto contiene `arguments of f refuted` con `  error: too many parameters calling f`, e non `implementation of f`

#### Scenario: un'implementazione non e' un errore
- **WHEN** `func int g(int x)<f>` ha un corpo e il modulo esegue `? g(3)`
- **THEN** nessun obbligo `implementation of` compare

### Requirement: Le astratte raggiunte da un ricevente esatto o da un altro modulo
L'obbligo `implementation of f` SHALL valere anche per un metodo astratto chiamato su un'istanza
esatta di una classe del modulo (`implementation of A.m`), per una variabile di cui `verify` sa che
contiene proprio l'astratta, e per un'astratta di un modulo letto chiamata con `q.p()` o presa con
`from q import p` (`implementation of q.p`).

#### Scenario: un metodo astratto su un'istanza esatta
- **WHEN** la classe `A` dichiara `proc m() abstract` e il modulo esegue `var A a := A()` e `a.m()`
- **THEN** il rapporto contiene `implementation of A.m refuted`

#### Scenario: un'astratta di un modulo importato
- **WHEN** il modulo `q` dichiara `proc pq() abstract` e il programma esegue `import q` e `q.pq()`
- **THEN** il rapporto contiene `implementation of q.pq refuted`

#### Scenario: una variabile che contiene l'astratta
- **WHEN** il modulo dichiara `func int f(int x) abstract`, `var f k := f` ed esegue `? k(1)`
- **THEN** il rapporto contiene `implementation of f refuted`

### Requirement: Le chiamate incerte di un'astratta non danno obblighi
La chiamata di un valore di cui `verify` sa solo che e' del tipo di un'astratta (un parametro `t1 f`),
di un metodo astratto su `this` o su un ricevente non esatto (una classe derivata puo' ridefinirlo) e
`inherited` SHALL NOT dare l'obbligo `implementation of`, ne' `proved` ne' `not proved`: restano
modellate come prima.

#### Scenario: un parametro del tipo di un'astratta
- **WHEN** `func int! t1(int! i) abstract` e `func int! t3(int! i, t1 f)` con corpo `result := f(i)`
- **THEN** nessun obbligo `implementation of` compare sulla riga di `f(i)`, e l'obbligo `type of result` di `t3` resta `proved`

#### Scenario: un metodo astratto su un parametro
- **WHEN** la classe `A` dichiara `proc m() abstract` e `proc chiama(A x)` esegue `x.m()`
- **THEN** nessun obbligo `implementation of` compare
