## ADDED Requirements

### Requirement: Le chiamate ai metodi su un ricevente esatto sono risolte
Una chiamata posizionale `o.m(args)` (`CALL n` senza i flag `N` e `S`) SHALL essere risolta come una
chiamata a una func del modulo quando `o` è certamente un'istanza di una classe `C` non generica del
modulo con una tabella dei membri nota, e `m` è un suo metodo non generico, senza parametri `@` né
variadici, con almeno tanti parametri quanti argomenti. Il metodo SHALL essere quello che l'interprete
esegue per `C`, e i suoi obblighi si chiamano `pre of <D>.m`, con `D` la classe che lo dichiara.

#### Scenario: pre di un metodo violato
- **WHEN** la classe `A` ha `func int m(int! x)` con `pre x > 0` e una proc esegue `var any a := A()` e `? a.m(0)`
- **THEN** il rapporto contiene `pre of A.m refuted`

#### Scenario: post di un metodo usato
- **WHEN** `m` ha anche `post result = x + 1` ed è `pure`, e la proc esegue `assert a.m(1) = 2`
- **THEN** l'`assert` è `proved`

#### Scenario: metodo ereditato
- **WHEN** `B` deriva da `A` senza ridefinire `m` e la proc esegue `var B b := B()` e `? b.m(0)`
- **THEN** il rapporto contiene `pre of A.m refuted`

#### Scenario: metodo ridefinito
- **WHEN** `D` deriva da `A` e ridefinisce `m` senza `pre`, e la proc esegue `var D d := D()` e `? d.m(0)`
- **THEN** il rapporto non contiene `pre of A.m` per quella chiamata

#### Scenario: argomento di tipo sbagliato
- **WHEN** la proc esegue `? a.m(nil)` con `a := A()`
- **THEN** il rapporto contiene `type of x refuted`

### Requirement: this nel metodo chiamato è il ricevente
Nella testa e nella coda di un metodo di una chiamata risolta `this` SHALL essere il ricevente della
chiamata.

#### Scenario: pre su this
- **WHEN** un metodo `proc solo()` di `A` ha `pre this is B`, con `B` una derivata di `A`, e una proc esegue `var A a := A()` e `a.solo()`
- **THEN** il rapporto contiene `pre of A.solo refuted`

#### Scenario: pre su this rispettato
- **WHEN** la proc esegue `var B b := B()` e `b.solo()`
- **THEN** l'obbligo `pre of A.solo` di quella chiamata non è `refuted` né `not proved` (vale per costruzione e con `--all` è `proved` o non è elencato)

### Requirement: Leggere un metodo di un ricevente esatto non esegue codice
`o.m`, con `o` certamente un'istanza di una classe non generica del modulo e `m` un suo metodo, SHALL
NOT avere gli effetti di una chiamata: le variabili del modulo restano come sono.

#### Scenario: variabile del modulo dopo la lettura di un metodo
- **WHEN** una proc del modulo assegna `g := 2` (quindi `g` non è stabile) e il codice di modulo esegue `var int g := 1`, `var A a := A()`, `var any f := a.m` e poi `assert g = 1`
- **THEN** l'`assert` è `proved`

### Requirement: I tipi del modulo nei metodi
In un metodo di una classe non generica del modulo, una classe, un alias o un enum del modulo letto per
nome SHALL essere quel tipo quando la classe blocca il nome (lo usa nudo nei suoi metodi), come nelle
func del modulo; altrimenti SHALL restare un tipo ignoto.

#### Scenario: is con una classe del modulo in un metodo
- **WHEN** un metodo di `A` esegue `assert is(this, A)`
- **THEN** l'`assert` è `proved`

### Requirement: I riceventi non esatti restano opachi
Una chiamata `o.m(args)` con `o` che può essere un'istanza di una classe derivata (un parametro, un
attributo, una variabile del modulo letta in una funzione, `this`, `m()` nudo in un metodo) SHALL
restare opaca come una chiamata non risolta: una ridefinizione, anche di un altro modulo, può non
rispettare i contratti di `C.m`.

#### Scenario: un parametro come ricevente
- **WHEN** una `proc p(A! a)` esegue `? a.m(0)`
- **THEN** il rapporto non contiene `pre of A.m` per quella chiamata
