## ADDED Requirements

### Requirement: L'aritmetica dei float
Con operandi non nil di cui `verify` sa che sono `float`, o un `float` e un `int`, `+ - * /`, il meno
unario e i confronti `= <> < <= > >=` SHALL dare l'obbligo `operand` dimostrato, nessun obbligo
`overflow` né `division by zero`, e un risultato `float` non nil (un `bool` per i confronti). `div` e
`mod` con un operando `float` SHALL essere un errore certo `operand`.

#### Scenario: sottrazione di float
- **WHEN** si verifica `func float! f(float! a, float! b)` con il corpo `result := a - b`
- **THEN** con `--all` nessun obbligo della riga è `not proved` o `refuted`

#### Scenario: argomento float di un built-in
- **WHEN** il corpo è `result := math.Hypot(a - b, a + b)`
- **THEN** gli obblighi `argument x of math.Hypot` e `argument y of math.Hypot` non sono `not proved`

#### Scenario: mod con un float
- **WHEN** una func esegue `? a mod 2` con `float! a`
- **THEN** il rapporto contiene `operand refuted`

### Requirement: Stringhe e date negli operatori
Con operandi non nil di genere noto, `str + str` SHALL dare una stringa non nil e i confronti fra
stringhe, fra `date`/`datetime` (in ogni ordine) e fra due `clocktime` SHALL dare un `bool`, senza
obbligo `operand` non dimostrato. Le altre combinazioni di genere noto (`str + int`, `-` su una
stringa, aritmetica sulle date) SHALL essere errori certi `operand`.

#### Scenario: concatenazione
- **WHEN** una func esegue `result := s + "x"` con `str! s` e risultato `str!`
- **THEN** né `operand` né `type of result` sono `not proved`

#### Scenario: stringa più intero
- **WHEN** una func esegue `? s + 1` con `str! s`
- **THEN** il rapporto contiene `operand refuted`

### Requirement: Il tipo dichiarato degli attributi
`o.x`, con `o` un'istanza di una classe non generica del modulo con tabella dei membri nota e `x` un
suo attributo non `local` di tipo modellato, SHALL essere un valore del tipo dichiarato di `x`, `nil`
compreso, su qualunque ricevente. In un metodo della classe, un nome nudo che è un attributo (non un
parametro né una variabile locale) SHALL essere l'attributo di `this`.

#### Scenario: un attributo float letto da un parametro
- **WHEN** `class point` dichiara `var float x` e una func con parametro `point! p` esegue `? p.x + 1`
- **THEN** l'obbligo `operand` è `not proved` con un controesempio in cui l'attributo è nil, e nessun `overflow` è elencato

#### Scenario: un attributo nudo in un metodo
- **WHEN** un metodo di `point` esegue `? x + 1.0`
- **THEN** l'obbligo `operand` è come nello scenario precedente

### Requirement: Gli attributi non nil con un valore iniziale
Un attributo dichiarato `T!` con un valore iniziale nel corpo della classe SHALL essere non nil quando
è letto fuori dagli inizializzatori della classe. Su un'istanza esatta di una classe del modulo i cui
inizializzatori, in tutta la gerarchia, non chiamano codice è un fatto; altrimenti SHALL essere
un'ipotesi segnalata: l'esito di un obbligo dimostrato solo grazie a lei è `proved assuming attributes`.

#### Scenario: euclidea
- **WHEN** `point` dichiara `var float! x := 0.0, y := 0.0` e si verifica con `--all` `func float euclidea(point! x, point! y)` con il corpo `result := math.Hypot(x.x - y.x, x.y - y.y)`
- **THEN** gli obblighi `operand` e `argument ... of math.Hypot` sono `proved assuming attributes` e nessuno è `not proved`

#### Scenario: un'istanza esatta
- **WHEN** la classe `point` non ha altri inizializzatori e una proc esegue `var point p := point()` e `? p.x - 1.0`
- **THEN** l'obbligo `operand` è `proved`

#### Scenario: senza valore iniziale
- **WHEN** `point` dichiara `var float! x` senza valore e una func con parametro `point! p` esegue `? p.x - 1.0`
- **THEN** l'obbligo `operand` è `not proved`

### Requirement: Il valore di un attributo dipende dall'oggetto e dallo stato
Due letture dello stesso attributo dello stesso oggetto senza scritture né chiamate in mezzo SHALL dare
lo stesso valore. Dopo una scrittura precisa `o.x := v` SHALL valere `o.x = v`; gli altri attributi,
lo stesso attributo di un oggetto diverso, le lunghezze e le chiavi dei contenitori SHALL restare
quelli di prima. Una scrittura in un contenitore SHALL lasciare gli attributi come sono.

#### Scenario: lettura dopo scrittura
- **WHEN** un metodo di `C` (con `var int n`) esegue `n := 3` e poi `assert n = 3`
- **THEN** l'`assert` è `proved`

#### Scenario: due letture
- **WHEN** una func con parametro `C! c` esegue `assert c.n = c.n`
- **THEN** l'`assert` è `proved`

#### Scenario: un altro oggetto
- **WHEN** un metodo di `C` con parametro `C! altro` esegue `n := 1`, `altro.n := 2` e poi `assert n = 1`
- **THEN** l'`assert` non è `proved`: `altro` può essere `this`

### Requirement: Scritture precise e scritture come una chiamata
Una scrittura di un attributo SHALL essere precisa quando è su `this` in un metodo della classe (nuda o
con `this.`) oppure su un'istanza esatta di una classe del modulo senza invarianti in tutta la
gerarchia, e l'attributo non è protetto da uno stato. Ogni altra scrittura SHALL essere seguita dagli
effetti di una chiamata, perché l'interprete può eseguire codice (invarianti, stati).

#### Scenario: un parametro scritto da fuori
- **WHEN** una proc con parametro `C! c` esegue `c.n := 3` e poi `assert c.n = 3`
- **THEN** l'`assert` è `not proved`

#### Scenario: un'istanza esatta scritta da fuori
- **WHEN** una proc esegue `var C c := C()`, `c.n := 3` e poi `assert c.n = 3`
- **THEN** l'`assert` è `proved`

### Requirement: Le chiamate cambiano gli attributi
Dopo una chiamata qualunque (anche risolta) gli attributi di tutti gli oggetti SHALL avere un valore
qualunque del loro tipo, approssimato, come le variabili del modulo.

#### Scenario: attributo dopo una chiamata
- **WHEN** un metodo di `C` esegue `n := 1`, poi chiama una `proc q()` del modulo, poi `assert n = 1`
- **THEN** l'`assert` è `not proved`

### Requirement: Gli oggetti nuovi
`C()`, con `C` una classe del modulo senza `Init` né valori iniziali degli attributi in tutta la
gerarchia, SHALL dare un oggetto diverso da ogni oggetto raggiungibile dallo stato prima della
costruzione, con tutti gli attributi `nil`.

#### Scenario: attributo di un oggetto nuovo
- **WHEN** una proc esegue `var C c := C()` (con `var int n`, nessun valore iniziale) e poi `assert c.n = nil`
- **THEN** l'`assert` è `proved`

#### Scenario: un oggetto nuovo non è un parametro
- **WHEN** un metodo di `C` esegue `n := 1`, `var C b := C()`, `b.n := 2` e poi `assert n = 1`
- **THEN** l'`assert` è `proved`

### Requirement: Gli attributi all'ingresso sono ingressi
Un attributo letto nella versione dello stato d'ingresso dell'unità, di un oggetto che è un ingresso
(parametro, `this`, variabile del modulo), SHALL comparire nel controesempio come `<ingresso>.<x> =
<valore>`. Un obbligo che ne dipende SHALL poter essere `refuted` quando la classe dichiarante non ha
invarianti in tutta la gerarchia; altrimenti SHALL essere al più `not proved`.

#### Scenario: un attributo nel controesempio
- **WHEN** una func con parametro `C! c` (`var int n`, nessun invariante) esegue `assert c.n > 0`
- **THEN** il rapporto contiene `assert refuted` e un controesempio con `c.n = <valore>`

#### Scenario: una classe con un invariante
- **WHEN** `C` ha `invariant n > 0` e la func esegue `assert c.n > -5`
- **THEN** l'`assert` non è `refuted`

## MODIFIED Requirements

### Requirement: Il riepilogo conta le leggi usate
Senza `--all` le righe `proved assuming laws`, `proved assuming attributes` e `proved assuming laws and
attributes` SHALL restare nascoste come le `proved`; il controesempio di un obbligo non dimostrato in
un'unita' con ipotesi SHALL venire dall'ultima query fatta. Il riepilogo SHALL contare questi esiti fra
i `proved` e aggiungere dopo `<p> proved` le parti non nulle fra `<l> assuming laws` e `<a> assuming
attributes`, fra parentesi e separate da `, `; il codice di uscita SHALL dipendere solo dai `refuted`.

#### Scenario: un riepilogo con una legge
- **WHEN** l'unico obbligo di un programma e' l'`assert` della simmetria dello scenario precedente
- **THEN** l'ultima riga e' `verify: 1 proved (1 assuming laws), 0 refuted, 0 not proved` e il codice di uscita e' 0

#### Scenario: un riepilogo con leggi e attributi
- **WHEN** un programma ha un obbligo `proved assuming laws` e due `proved assuming attributes`
- **THEN** il riepilogo contiene `3 proved (1 assuming laws, 2 assuming attributes)` (più gli altri `proved`)

### Requirement: Le leggi a una riga sono ipotesi segnalate
`verify` SHALL usare come ipotesi le leggi a una riga delle func pure e delle astratte pure del
modulo, istanziate sulle applicazioni del loro soggetto nell'unita'. Un obbligo non dimostrato SHALL
essere riprovato con le sole ipotesi sugli attributi (`proved assuming attributes`), poi con le sole
leggi (`proved assuming laws`), poi con entrambe (`proved assuming laws and attributes`), saltando le
query senza ipotesi nuove.

#### Scenario: la simmetria di un'astratta
- **WHEN** il modulo ha `func int distanza(int a, int b) pure abstract`, `law distanza.simmetria(int a, int b) distanza(a, b) = distanza(b, a)` e `func int g(distanza d, int! x, int! y)` con `assert d(x, y) = d(y, x)`, e si esegue `verify --all`
- **THEN** la riga dell'`assert` e' `assert proved assuming laws`

#### Scenario: senza la legge
- **WHEN** lo stesso modulo non ha la legge
- **THEN** l'`assert` e' `not proved`

#### Scenario: un argomento fuori dal tipo della legge
- **WHEN** nello stesso modulo con la legge `g` dichiara `int x` (senza `!`)
- **THEN** l'`assert` e' `not proved`, con un controesempio in cui `x` e' nil: la legge, sui soli `int`, non copre `nil`
