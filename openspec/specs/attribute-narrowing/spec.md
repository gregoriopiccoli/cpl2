# attribute-narrowing Specification

## Purpose
Una classe derivata dà a un attributo ereditato un tipo più stretto con `redef`: quando è ammesso, su quali scritture vale, che cosa succede con più basi.

## Requirements

### Requirement: redef restringe un attributo ereditato
Nel corpo di una classe `redef <tipo> <nome>[, <nome>]...` SHALL dare a un attributo ereditato e aperto (vedi `liskov-classes`) un tipo piu' stretto negli oggetti della classe e delle sue derivate. L'attributo SHALL restare lo stesso della base, con il suo valore iniziale, `const`, `local` e stato.

#### Scenario: camere condivise
- **WHEN** `class Person not liskov` ha `var Person roommate` e `proc RoomMate(Person p)` con `roommate := p`, `class Man(Person)` ha `redef Man roommate`, e con `-c` si esegue `Man().RoomMate(Woman())`
- **THEN** l'errore e' `roommate: value <instance of m.Woman> is not compatible with type <class m.Man>`, sulla riga di `roommate := p`

#### Scenario: la base non cambia
- **WHEN** nello stesso programma si esegue `Person().RoomMate(Woman())`
- **THEN** l'assegnazione riesce

### Requirement: Il tipo ristretto vale per ogni scrittura
Ogni scrittura dell'attributo, dai metodi della base, della derivata o da fuori, SHALL usare il tipo ristretto con le regole di un attributo dichiarato `var`: controllo con `-c`, promozione e marcatura sempre.

#### Scenario: scrittura da fuori
- **WHEN** con `-c` si esegue `p.roommate := Woman()` e `p`, dichiarato `Person`, contiene un `Man`
- **THEN** l'assegnazione fallisce come nel metodo

#### Scenario: senza -c
- **WHEN** lo stesso programma gira senza `-c`
- **THEN** l'assegnazione riesce

### Requirement: Condizioni di redef
Alla dichiarazione della classe, anche senza `-c`, il nome SHALL essere un attributo di una base e il tipo un sottotipo di quello che ha nelle basi; altrimenti la dichiarazione SHALL fallire.

#### Scenario: nome sbagliato
- **WHEN** `class Man(Person)` contiene `redef Man roomate` e la base ha `roommate`
- **THEN** l'errore e' `class m.Man: redef roomate: no base class has this attribute`

#### Scenario: tipo che non restringe
- **WHEN** `class B(A)` contiene `redef str x` e in `A`, `not liskov`, c'e' `var int x`
- **THEN** l'errore e' `class m.B: redef x: str is not a subtype of int, its type in m.A`

#### Scenario: var resta un errore
- **WHEN** `class Man(Person)` contiene `var Man roommate`
- **THEN** l'errore e' `class m.Man: attribute 'roommate' already defined in base class m.Person`

### Requirement: redef e piu' basi
Se lo stesso attributo arriva da due basi con due tipi diversi, la classe SHALL restringerlo con un `redef` adatto a tutte e due; altrimenti la dichiarazione SHALL fallire.

#### Scenario: diamante
- **WHEN** `Person` e' `not liskov`, `A(Person)` ha `redef Man roommate`, `B(Person)` ha `redef Woman roommate` e si dichiara `class C(A, B)` senza `redef`
- **THEN** l'errore e' `class m.C: attribute 'roommate' has different types in m.A and m.B: narrow it with redef`

### Requirement: redef non e' una parola riservata
`redef` SHALL avere questo significato solo come prima parola di un'istruzione nel corpo di una classe. In una classe senza basi o dentro un `with` della classe SHALL essere un errore di compilazione.

#### Scenario: una variabile redef
- **WHEN** un programma contiene `var int redef := 1` e `? redef`
- **THEN** compila e stampa `1`

#### Scenario: nessuna base
- **WHEN** `class A` senza basi contiene `redef int x`
- **THEN** il compilatore segnala `'redef' in a class without base classes`
