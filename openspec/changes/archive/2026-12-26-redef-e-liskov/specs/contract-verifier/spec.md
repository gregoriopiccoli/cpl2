## ADDED Requirements

### Requirement: Chiamate di un metodo aperto
Per `a.m(...)`, con `m` aperto e `a` di una classe forse derivata, `verify` SHALL guardare il metodo della classe dichiarata e le ridefinizioni delle classi note. Se una non accetta numero, nomi o tipi degli argomenti, SHALL dare `call of <C>.<m> not proved` con una riga `reason:` che nomina i metodi che non li accettano. SHALL NOT dare `refuted`.

#### Scenario: gli animali
- **WHEN** `Animal` e' `not liskov`, `proc sfama(Animal! a, Cibo! c)` esegue `a.Mangia(c)`, `Mucca.Mangia` prende `Erba c` e `Lupo.Mangia` prende `Carne c`
- **THEN** compare `call of Animal.Mangia not proved` con `reason: Lupo.Mangia takes Carne c, Mucca.Mangia takes Erba c`

#### Scenario: nessuna ridefinizione restringe
- **WHEN** tutte le ridefinizioni note accettano gli argomenti
- **THEN** non compare nessuna riga

#### Scenario: la classe esatta
- **WHEN** `var Animal l := Lupo()` e poi `l.Mangia(Erba())`
- **THEN** l'obbligo resta `type of c refuted`

### Requirement: La classe provata con is e switch type
Dentro un ramo in cui `is` o `switch type` hanno stabilito la classe di un valore, `verify` SHALL considerare solo quella classe e le sue derivate note.

#### Scenario: case Lupo
- **WHEN** `switch type a` ha `case Lupo` e nel ramo si esegue `a.Mangia(Carne())`
- **THEN** non compare nessuna riga per quella chiamata

### Requirement: Chiamate di un metodo vincolato
Se il metodo e' vincolato, `verify` SHALL dare per gli argomenti gli stessi obblighi di una chiamata risolta, anche quando la classe esatta non si conosce, e SHALL usare per il risultato il tipo dichiarato nella base. Contratti ed effetti SHALL restare sconosciuti.

#### Scenario: argomento sbagliato
- **WHEN** `class A` ha `proc p(int a)` e `proc usa(A! x)` esegue `x.p("ciao")`
- **THEN** l'obbligo `type of a` e' `refuted`

#### Scenario: argomento giusto
- **WHEN** `usa` esegue `x.p(1)`
- **THEN** non compare nessuna riga, come per ogni obbligo ovvio

### Requirement: Attributi ristretti con redef
Una scrittura di un attributo aperto SHALL essere `proved` solo se il valore va bene per tutte le classi note a cui l'oggetto puo' appartenere; altrimenti `type of <x> not proved`, con una riga `reason:` che nomina le classi che lo restringono. Su un'istanza di classe esatta SHALL valere il tipo di quella classe.

#### Scenario: il metodo della base
- **WHEN** `Person.RoomMate(Person p)` esegue `roommate := p`, `Person` e' `not liskov` e `Man` ha `redef Man roommate`
- **THEN** compare `type of roommate not proved` con `reason: Man.roommate is Man`

#### Scenario: istanza esatta
- **WHEN** `var Person u := Man()` e poi `u.roommate := Woman()`
- **THEN** l'obbligo e' `refuted`

### Requirement: Le regole sulle ridefinizioni vincolate nell'obbligo class
L'obbligo `class C` SHALL comprendere le regole di `redef`, delle ridefinizioni e delle interfacce, con lo stesso messaggio dell'interprete, e SHALL essere `not proved` quando un tipo coinvolto non e' modellato.

#### Scenario: firma diversa
- **WHEN** una derivata cambia il tipo di un parametro di un metodo vincolato
- **THEN** l'obbligo `class` e' `refuted` e la riga `error:` e' il messaggio dell'interprete

## MODIFIED Requirements

### Requirement: I riceventi non esatti restano opachi
Di una chiamata `o.m(args)` con `o` che può essere un'istanza di una classe derivata (un parametro, un
attributo, una variabile del modulo letta in una funzione, `this`, `m()` nudo in un metodo) `verify` SHALL NOT
usare il corpo né i contratti di `C.m`, e SHALL trattarne gli effetti come quelli di una chiamata non risolta:
una ridefinizione, anche di un altro modulo, può non rispettare i contratti. Gli argomenti e il tipo del
risultato seguono i requisiti sui metodi vincolati e aperti.

#### Scenario: un parametro come ricevente
- **WHEN** una `proc p(A! a)` esegue `? a.m(0)`
- **THEN** il rapporto non contiene `pre of A.m` per quella chiamata
