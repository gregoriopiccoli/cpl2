## ADDED Requirements

### Requirement: L'obbligo post of C.m di una ridefinizione
Per ogni metodo di una classe del modulo che deve mantenere dei `post` ereditati, `verify` SHALL dare a fine metodo l'obbligo `post of C.m` per ognuno, con i parametri d'ingresso e sotto l'ipotesi dei `pre` della base. SHALL essere `refuted` anche con valori approssimati, se il percorso non lo e' e nessun valore possibile lo soddisfa.

#### Scenario: una commissione
- **WHEN** `ConCommissione.Preleva` esegue `amount := amount + 1`, `inherited(amount)` e `Conto.Preleva` ha `post saldo = old.saldo - amount`
- **THEN** compare `post of Conto.Preleva refuted` sulla riga dell'`end`

#### Scenario: la base chiamata com'e'
- **WHEN** `Limitato.Preleva` esegue solo `inherited(amount)`
- **THEN** `post of Conto.Preleva` e' `proved`

### Requirement: L'obbligo pre wider than C.m
Per ogni `pre` di una ridefinizione che deve mantenere il contratto di `C.m`, `verify` SHALL dare l'obbligo `pre wider than C.m`: con i `pre` di `C.m` vale anche quel `pre`.

#### Scenario: un limite in piu'
- **WHEN** `Conto.Preleva` ha `pre n > 0` e `Limitato.Preleva` ha `pre n > 0 and n <= 10`
- **THEN** compare `pre wider than Conto.Preleva refuted` con `counterexample: n = 11`

### Requirement: Contratti ereditati da un altro modulo
Quando il metodo ridefinito e' di un altro modulo e ha un contratto, i due obblighi SHALL essere `not proved` con `reason: the contract is in another module`.

#### Scenario: base importata
- **WHEN** `class Vicino(q.Lontano)` ridefinisce `p`, che in `q` ha un `post`
- **THEN** compare `post of q.Lontano.p not proved`

### Requirement: Il contratto su un ricevente non esatto
Alla chiamata `o.m(args)` di un metodo vincolato, con `o` che puo' essere di una derivata, `verify` SHALL dare l'obbligo `pre of C.m` del metodo della classe dichiarata, mai `refuted` e non usato come ipotesi dopo la chiamata, e SHALL supporre dopo la chiamata i `post` promessi, a condizione che all'ingresso valessero i loro `pre`. Con riferimenti `@`, variadici o un metodo di un altro modulo il contratto SHALL restare sconosciuto.

#### Scenario: il post serve
- **WHEN** `proc paga(Conto! c)` ha `pre c.saldo >= 0`, esegue `c.Preleva(50)` e poi `assert c.saldo = prima - 50`
- **THEN** l'`assert` e' `proved`

#### Scenario: il pre non si suppone
- **WHEN** `proc libero(Conto! c, int! n)` esegue `c.Preleva(n)`, `assert n > 0`
- **THEN** `pre of Conto.Preleva` e' `not proved` e l'`assert` non e' `proved`

### Requirement: inherited è una chiamata risolta
In un metodo di una classe non generica del modulo `inherited(args)`, `inherited.m(args)` e `X.m(args)` SHALL essere risolte come una chiamata su un ricevente esatto, con il metodo della base e `this`: `pre of A.m`, i `post` come ipotesi, il tipo del risultato. Se le basi non sono tutte del modulo il valore SHALL essere sconosciuto, con gli effetti di una chiamata, senza fermare l'unità.

#### Scenario: metodo con inherited
- **WHEN** `B.f()` ritorna `inherited() + 1` e `A.f` è `func int! f()`
- **THEN** l'obbligo `operand` di quella riga non compare: il risultato non è nil

### Requirement: Corpo ed effetti di un ricevente non esatto
Di una chiamata `o.m(args)` con `o` che può essere un'istanza di una classe derivata (un parametro, un
attributo, una variabile del modulo letta in una funzione, `this`, `m()` nudo in un metodo) `verify` SHALL NOT
usare il corpo di `C.m`, e SHALL trattarne gli effetti come quelli di una chiamata non risolta. I contratti, gli
argomenti e il tipo del risultato seguono i requisiti sui metodi vincolati e aperti.

#### Scenario: un metodo aperto
- **WHEN** `A` è `not liskov` e una `proc p(A! a)` esegue `? a.m(0)`
- **THEN** il rapporto non contiene `pre of A.m` per quella chiamata

## REMOVED Requirements

### Requirement: I riceventi non esatti restano opachi
**Reason**: i contratti si ereditano, quindi quello della classe dichiarata vale anche per le derivate.
**Migration**: si vedano `Corpo ed effetti di un ricevente non esatto` e `Il contratto su un ricevente non esatto`.

### Requirement: inherited è una chiamata opaca
**Reason**: `inherited` nomina un metodo preciso, quindi la chiamata si risolve.
**Migration**: si veda il requisito `inherited è una chiamata risolta`.

## MODIFIED Requirements

### Requirement: Chiamate di un metodo vincolato
Se il metodo e' vincolato, `verify` SHALL dare per gli argomenti gli stessi obblighi di una chiamata risolta, anche quando la classe esatta non si conosce, e SHALL usare per il risultato il tipo dichiarato nella base. Gli effetti SHALL restare sconosciuti; i contratti seguono il loro requisito.

#### Scenario: argomento sbagliato
- **WHEN** `class A` ha `proc p(int a)` e `proc usa(A! x)` esegue `x.p("ciao")`
- **THEN** l'obbligo `type of a` e' `refuted`

#### Scenario: argomento giusto
- **WHEN** `usa` esegue `x.p(1)`
- **THEN** non compare nessuna riga, come per ogni obbligo ovvio
