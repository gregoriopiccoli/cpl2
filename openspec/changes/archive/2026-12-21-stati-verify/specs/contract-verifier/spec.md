## ADDED Requirements

### Requirement: Lo stato vale all'ingresso di un metodo protetto
In un metodo scritto dentro uno stato di una classe non generica del modulo, `verify` SHALL assumere
all'inizio del corpo che `this` sia nello stato, cioè che le condizioni `with` della catena, dalla più
esterna, valgano su `this`. La condizione SHALL essere valutata eseguendo le funzioni nascoste
`with.<k>` con `this` legato al ricevente, senza registrarne gli obblighi.

#### Scenario: un indice protetto dallo stato
- **WHEN** una classe `Pila` con `var array[int] dati := []` ha `with dati.Len > 0 NonVuota` e dentro `func int cima()` con `result := dati[dati.Len - 1]`
- **THEN** l'obbligo `index` della riga di `result` è `proved`

### Requirement: L'obbligo state of a una chiamata su un'istanza esatta
Una chiamata `o.m(...)` di un metodo dentro uno stato, con `o` un'istanza esatta di una classe non
generica del modulo, SHALL dare l'obbligo `state of C.m` (`C` la classe che dichiara il metodo) sulla
riga della chiamata, vero quando `o` è nello stato; un controesempio SHALL fermare l'interprete con
`m: the instance is not in state <modulo>.C.<Nome>`.

#### Scenario: un metodo chiamato fuori dallo stato
- **WHEN** una classe `Conto` con `var int saldo := 0` ha `with saldo > 0 Attivo` e dentro `proc preleva(int n)`, e una proc esegue `var Conto c := Conto()` e `c.preleva(1)`
- **THEN** il rapporto contiene `state of Conto.preleva refuted`

#### Scenario: un metodo chiamato nello stato
- **WHEN** `Conto` ha anche `proc versa() >> Attivo` (fuori dallo stato) e la proc esegue `var Conto c := Conto()`, `c.versa()`, `c.preleva(1)`
- **THEN** con `--all` il rapporto contiene `state of Conto.preleva proved`

### Requirement: L'obbligo state of su un ricevente non esatto
Una chiamata di un metodo dentro uno stato su un ricevente che può essere di una classe derivata (un
parametro, un attributo, `this`, `m()` nudo in un metodo) SHALL dare l'obbligo `state of C.m`, che
SHALL essere `proved` quando il ricevente è certamente nello stato e altrimenti `not proved`, mai
`refuted`; la chiamata SHALL restare opaca come prima.

#### Scenario: un parametro qualunque
- **WHEN** una proc `usa(Pila! q)` esegue `? q.cima()`
- **THEN** il rapporto contiene `state of Pila.cima not proved`

#### Scenario: un parametro controllato
- **WHEN** la proc esegue `if q.NonVuota` e nel ramo `? q.cima()`
- **THEN** con `--all` l'obbligo `state of Pila.cima` di quella riga è `proved`

### Requirement: Il predicato di uno stato
`o.Nome`, con `o` un'istanza di una classe non generica del modulo e `Nome` uno stato della classe (o
di una sua base), e `Nome` nudo in un metodo della classe, SHALL essere il valore `bool` non nil della
catena dello stato sul ricevente, senza gli effetti di una chiamata.

#### Scenario: il predicato dopo una transizione
- **WHEN** una proc esegue `var Conto c := Conto()`, `c.versa()` e `assert c.Attivo`
- **THEN** con `--all` l'obbligo `assert` è `proved`

#### Scenario: il predicato falso
- **WHEN** una proc esegue `var Conto n := Conto()` e `assert n.Attivo`
- **THEN** il rapporto contiene `assert refuted`

### Requirement: Lo stato come tipo
`C.Nome` SHALL essere un tipo modellato: un valore vi appartiene se è un'istanza di `C` (o di una
derivata) nella catena dello stato. `type of x` SHALL usarlo (nil compreso, come per `C`), `is` e
`switch type` con la regola di `is`, e un parametro dichiarato `C.Nome` SHALL essere all'ingresso nil
o un'istanza nello stato.

#### Scenario: una variabile di tipo stato
- **WHEN** una proc esegue `var Conto.Attivo v := Conto()`
- **THEN** il rapporto contiene `type of v refuted`

#### Scenario: un parametro di tipo stato
- **WHEN** una proc `mostra(Pila.NonVuota! q)` esegue `? q.cima()`
- **THEN** con `--all` l'obbligo `state of Pila.cima` è `proved`

### Requirement: Sottotipi fra stati
Uno stato annidato SHALL essere un sottotipo certo dello stato che lo contiene, e ogni stato della sua
classe e delle basi di questa; `type of x` fra tipi di questo genere SHALL essere dimostrato senza
valutare la catena.

#### Scenario: uno stato annidato in uno più largo
- **WHEN** una proc con un parametro `Pila.Piena! a` (`Piena` annidato in `NonVuota`) esegue `var Pila.NonVuota b := a`
- **THEN** con `--all` l'obbligo `type of b` è `proved`

### Requirement: La scrittura di un attributo protetto
Una scrittura di un attributo dichiarato dentro uno stato (`o.x := v`, `this.x := v`, `x := v` nudo in
un metodo) SHALL dare l'obbligo `state for x`, vero quando il ricevente è nello stato prima della
scrittura; un controesempio SHALL fermare l'interprete con `x: the instance is not in state ...`.

#### Scenario: un attributo scritto fuori dallo stato
- **WHEN** una classe `Porta` con `var bool aperta := false` ha `with aperta Aperta` con dentro `var str ospite`, e una proc esegue `var Porta p := Porta()` e `p.ospite := "Anna"`
- **THEN** il rapporto contiene `state for ospite refuted`

### Requirement: Una scrittura protetta può essere precisa
Una scrittura di un attributo protetto SHALL seguire le regole delle altre scritture di attributi
(precisa su `this` o su un'istanza esatta senza invarianti) quando la valutazione della catena non
esegue chiamate opache; altrimenti SHALL essere seguita dagli effetti di quelle chiamate.

#### Scenario: lettura dopo una scrittura protetta
- **WHEN** `Porta` ha `proc apri() >> Aperta` e una proc esegue `var Porta p := Porta()`, `p.apri()`, `p.ospite := "Anna"` e poi `assert p.ospite <> nil`
- **THEN** con `--all` l'obbligo `assert` è `proved`

### Requirement: Una condizione che chiama codice opaco
Quando la valutazione di una catena esegue una chiamata opaca (un metodo su un ricevente non esatto,
una funzione di un altro modulo), il suo risultato SHALL essere approssimato e il chiamante SHALL subire
gli effetti di quella chiamata; una catena che raggiunge di nuovo se stessa SHALL dare un `bool`
sconosciuto.

#### Scenario: una condizione che chiama un metodo di un attributo
- **WHEN** la condizione di uno stato è `aiuto.pronto()`, con `aiuto` un attributo di tipo `Aiuto!` e `pronto` una func pura di `Aiuto`, e un'istanza esatta chiama un metodo di quello stato
- **THEN** l'obbligo `state of` di quella chiamata è `not proved`

### Requirement: Le transizioni con la freccia
Un `pre` o un `post` che legge il predicato di uno stato (anche scritto con la freccia `A >> B`)
SHALL essere verificato con il valore della catena, come ogni altra espressione.

#### Scenario: una freccia su un parametro
- **WHEN** una proc `riempi(Rubinetto! r, int n) r.Chiuso >> r.Chiuso` è chiamata dal modulo su `Rubinetto()` appena costruito, in cui `aperto` vale `false` e `Chiuso` è `with not aperto Chiuso`
- **THEN** con `--all` l'obbligo `pre of riempi` di quella chiamata è `proved`

### Requirement: I valori iniziali letterali di un oggetto costruito
`C()` senza argomenti, con `C` una classe del modulo senza `Init` (nemmeno nelle basi) i cui valori
iniziali, propri ed ereditati, sono tutti letterali scalari (intero, `true`, `false`, `nil`, stringa,
float), SHALL dare un oggetto nuovo senza gli effetti di una chiamata, con ogni attributo modellato
uguale al suo valore iniziale (gli altri nil).

#### Scenario: un valore iniziale noto
- **WHEN** una proc esegue `var Conto c := Conto()` e `assert c.saldo = 0`
- **THEN** con `--all` l'obbligo `assert` è `proved`

### Requirement: Il post di una proc dopo la chiamata
A una chiamata risolta di una proc (anche di un metodo su un'istanza esatta), i suoi `post` SHALL
valere come ipotesi dopo la chiamata, come già per le func.

#### Scenario: una transizione dichiarata da una proc
- **WHEN** `proc versa() >> Attivo` è chiamata su un'istanza esatta
- **THEN** dopo la chiamata il predicato `Attivo` dell'istanza è vero per `verify`

### Requirement: Un attributo scritto con precisione e' esatto
Un attributo il cui valore viene tutto da scritture precise fatte sul cammino (un oggetto creato
nell'unità, poi scritto) SHALL essere esatto: un obbligo che ne dipende SHALL poter essere `refuted`.

#### Scenario: un attributo scritto in Init
- **WHEN** `proc Init(int d)` esegue `dim := d` e poi `for i := 0 to dim-1`
- **THEN** il rapporto contiene `operand refuted` con `d = nil`
