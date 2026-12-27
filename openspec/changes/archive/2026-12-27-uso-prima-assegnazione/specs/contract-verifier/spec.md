## ADDED Requirements

### Requirement: L'obbligo use of

Leggere un nome il cui tipo esclude `nil`, dichiarato senza valore, SHALL dare l'obbligo `use of <nome>` quando sul cammino puo' essere ancora `nil`. Dopo la lettura il nome SHALL essere considerato non nil.

#### Scenario: mai assegnata
- **WHEN** un programma dichiara `var int! i` e poi esegue `? i`
- **THEN** `use of i` e' `refuted`

#### Scenario: assegnata in un ramo solo
- **WHEN** `i` e' assegnata solo `if b`, con `b` parametro, e poi letta
- **THEN** `use of i` e' `refuted` e il controesempio da' il valore di `b`

#### Scenario: variabile di modulo letta in una funzione
- **WHEN** una funzione legge una variabile di modulo `var int! i` dichiarata senza valore
- **THEN** `use of i` non e' `proved`

### Requirement: L'obbligo value of

Alla fine di `Init`, o alla costruzione di una classe senza `Init`, ogni attributo che esclude `nil`, anche ereditato e non dentro un `with`, SHALL dare l'obbligo `value of <Classe>.<attributo>` se non ha un valore iniziale.

#### Scenario: Init completo
- **WHEN** `Init` assegna l'attributo in ogni cammino
- **THEN** `value of C.a` e' `proved`

#### Scenario: attributo dimenticato
- **WHEN** `Init` non assegna l'attributo
- **THEN** `value of C.a` e' `refuted`

### Requirement: Gli attributi non nil senza valore iniziale

Un attributo che esclude `nil`, letto fuori dalla costruzione, SHALL essere non nil anche se non ha un valore iniziale, come ipotesi segnalata (`proved assuming attributes`).

#### Scenario: attributo assegnato in Init
- **WHEN** un metodo legge `a`, dichiarato `var int! a` e assegnato in `Init`, e calcola `a * 2.0`
- **THEN** l'obbligo `operand` e' `proved assuming attributes`

## MODIFIED Requirements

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
- **THEN** l'obbligo `operand` è `proved assuming attributes`

### Requirement: Attributi delle classi importate

Di un attributo di una classe di un modulo letto, o ereditato da una sua classe, `verify` SHALL usare il tipo dichiarato. Leggerlo SHALL NOT contare come codice sconosciuto. Un `T!`, letto fuori dalla costruzione, SHALL essere non nil solo come ipotesi (`proved assuming attributes`).

#### Scenario: concatenare un attributo
- **WHEN** `nome` e' un `tui.Field` e si scrive `var str s := "Ciao " + nome.text`
- **THEN** l'obbligo `operand` e' `proved assuming attributes` e `type of s` e' `proved`

#### Scenario: attributo senza valore iniziale
- **WHEN** `c.vuoto` e' dichiarato `var str! vuoto` in un altro modulo e si scrive `var str! b := c.vuoto`
- **THEN** `type of b` e' `proved assuming attributes`
