## ADDED Requirements

### Requirement: Le classi con un delegato

L'obbligo `class C` SHALL seguire le regole dell'interprete anche per i delegati, con gli stessi messaggi. I membri inoltrati SHALL essere membri della classe: `o.x` su un membro inoltrato SHALL NOT essere confutato come nome mancante.

#### Scenario: un membro in due delegati
- **WHEN** l'interprete rifiuta una classe perche' un membro e' in due delegati
- **THEN** il rapporto contiene `class C refuted` e `error:` con lo stesso messaggio

#### Scenario: un attributo inoltrato
- **WHEN** una proc legge `s.width`, con `s` una `ConScrollbar` che lo inoltra
- **THEN** il rapporto non contiene `member width of ConScrollbar refuted`

### Requirement: Gli accessori al posto di un attributo inoltrato

Dove una classe scrive `get_x` o `set_x` per un attributo inoltrato, il rapporto SHALL contenere l'obbligo `get_x changes nothing visible` o `set_x changes no module variable`. SHALL essere `not proved`, con il motivo, se l'accessore modifica una variabile di modulo o, per `get_x`, un attributo non `local` o il contenuto di un oggetto, o se non si sa. SHALL NOT essere `refuted`.

#### Scenario: un risultato salvato
- **WHEN** `get_width` scrive solo un attributo `local` della classe
- **THEN** l'obbligo e' `proved`

#### Scenario: un contatore
- **WHEN** `get_width` scrive l'attributo `letture`, non `local`
- **THEN** l'obbligo e' `not proved` con `reason: it changes letture`

### Requirement: Il valore di un attributo inoltrato

Di un'istanza esatta un attributo inoltrato SHALL valere quanto quello del delegato, se la classe non scrive il suo `get_x`; altrimenti se ne SHALL conoscere solo il tipo. Un metodo inoltrato SHALL contare come una chiamata sconosciuta.

#### Scenario: la scrittura sul delegato
- **WHEN** una proc esegue `var Conto c := Conto()`, `var Nudo d := Nudo(c)`, `c.saldo := 5` e poi `assert d.saldo = 5`, con `Nudo` che inoltra tutto
- **THEN** l'`assert` e' `proved`

#### Scenario: un altro nome
- **WHEN** `var Conto p := Nudo(c)`, `prima := p.saldo`, `c.saldo := 1000` e poi `assert p.saldo = prima`
- **THEN** l'`assert` non e' `proved`

## MODIFIED Requirements

### Requirement: Il valore di un attributo dipende dall'oggetto e dallo stato
Due letture dello stesso attributo dello stesso oggetto senza scritture né chiamate in mezzo SHALL dare
lo stesso valore. Dopo una scrittura precisa `o.x := v` SHALL valere `o.x = v`; gli altri attributi,
le lunghezze e le chiavi dei contenitori SHALL restare quelli di prima. Dopo la scrittura di un altro
oggetto, di un contenitore o di una variabile di modulo, un attributo SHALL restare solo se l'oggetto è
`this` o costruito nell'unità, e la sua classe ha l'attributo di suo, non inoltrato.

#### Scenario: lettura dopo scrittura
- **WHEN** un metodo di `C` (con `var int n`) esegue `n := 3` e poi `assert n = 3`
- **THEN** l'`assert` è `proved`

#### Scenario: due letture
- **WHEN** una func con parametro `C! c` esegue `assert c.n = c.n`
- **THEN** l'`assert` è `proved`

#### Scenario: un altro oggetto
- **WHEN** un metodo di `C` con parametro `C! altro` esegue `n := 1`, `altro.n := 2` e poi `assert n = 1`
- **THEN** l'`assert` non è `proved`: `altro` può essere `this`

#### Scenario: un oggetto che può delegare
- **WHEN** una proc con `Conto! p` e `any collega` costruisce `n`, chiama `collega(p, n)`, salva `p.saldo` in `prima`, scrive `n.saldo := 1000` e poi ha `assert p.saldo = prima`
- **THEN** l'`assert` è `not proved`, perché `p` può essere un oggetto che delega a `n`
