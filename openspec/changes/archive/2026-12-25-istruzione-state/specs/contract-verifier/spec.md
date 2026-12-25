## ADDED Requirements

### Requirement: verify controlla uno state

Uno `state o.S` SHALL essere un obbligo, e dopo SHALL valere come ipotesi, come un `assert`.

#### Scenario: metodo dello stato dopo lo state
- **WHEN** un parametro `File! f` e' seguito da `state f.Opened` e da `f.Read()`, metodo dello stato `Opened`
- **THEN** `state of File.Read` e' `proved`

### Requirement: verify conosce lo stato nei rami di switch state

Nel ramo di un `case` SHALL valere come ipotesi che l'oggetto e' in uno degli stati elencati.

#### Scenario: ramo Closed
- **WHEN** nel ramo `case Closed` c'e' `f.Open("a")`, metodo dello stato `Closed`
- **THEN** `state of File.Open` e' `proved`

### Requirement: verify avvisa se gli stati non sono coperti

Se uno `switch state` non ha `else` e `verify` non dimostra che un `case` e' sempre vero per un oggetto non `nil`, SHALL dare un obbligo `not proved`, mai `refuted`.

#### Scenario: manca un caso
- **WHEN** la classe ha gli stati `Opened` e `Closed`, uno il contrario dell'altro, e c'e' solo `case Opened`
- **THEN** la copertura e' `not proved`

#### Scenario: tutti i casi
- **WHEN** ci sono `case Opened` e `case Closed`
- **THEN** la copertura e' `proved`

### Requirement: Lo stato del risultato di una chiamata

Se una func dichiara un risultato con uno stato, `verify` SHALL dare l'obbligo `type of result` anche alla fine del corpo. Dopo una chiamata risolta il risultato SHALL essere `nil`, se il tipo lo
ammette, o in quello stato.

#### Scenario: chi chiama
- **WHEN** `func File.Opened! apri(str! n)` e' seguita da `var File! h := apri("x")` e `h.Read()`
- **THEN** `state of File.Read` e' `proved`

#### Scenario: la func cambia lo stato dopo result
- **WHEN** il corpo esegue `result := f` e poi `f.Close()`
- **THEN** `type of result` alla fine non e' `proved`

### Requirement: verify segue il modo di un File

`verify` SHALL seguire se un `file.File` e' chiuso, aperto in lettura o in scrittura attraverso `file.Open`, `Open` con un modo letterale e `Close`, e SHALL dimenticarlo dopo codice che non conosce.
Ogni metodo che legge o scrive SHALL dare un obbligo `pre of File.<metodo>`.

#### Scenario: lettura dopo state
- **WHEN** il programma esegue `f := file.Open("a.txt")`, `state f.Opened` e `f.Read()`
- **THEN** `pre of File.Read` e' `proved`

#### Scenario: lettura dopo Close
- **WHEN** nella stessa proc il programma esegue `f.Close()` e poi `f.Read()`
- **THEN** `pre of File.Read` e' `refuted`
