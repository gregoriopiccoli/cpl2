## ADDED Requirements

### Requirement: Attributi per nome con un nome costante

Quando `verify` conosce il testo di `name`, `o.LoadAttr(name)` e `o.StoreAttr(name, v)` SHALL avere gli obblighi, il valore e gli effetti di `o.x` e di `o.x := v`.

#### Scenario: un membro che manca
- **WHEN** una proc esegue `var C c := C()` e `? c.LoadAttr("q")`, e `C` non ha `q`
- **THEN** il rapporto contiene `member q of C refuted`

#### Scenario: un tipo sbagliato
- **WHEN** `x` e' un `int` di `C` e una proc esegue `var C c := C()` e `c.StoreAttr("x", "a")`
- **THEN** il rapporto contiene `type of x refuted`

#### Scenario: il valore scritto
- **WHEN** `C` e' una classe senza invarianti e una proc esegue `var C c := C()`, `c.StoreAttr("x", 7)` e `assert c.x = 7`
- **THEN** con `--all` l'`assert` e' `proved`

### Requirement: LoadAttr con un nome qualunque

Con un nome che `verify` non conosce, `LoadAttr` su un'istanza SHALL dare un valore qualunque, senza effetti, e l'obbligo `pre of instance.LoadAttr`, `not proved`.

#### Scenario: gli attributi restano
- **WHEN** una proc con un parametro `str! n` costruisce `c`, esegue `c.x := 1`, `? c.LoadAttr(n)` e `assert c.x = 1`
- **THEN** il rapporto contiene `pre of instance.LoadAttr not proved` e l'`assert` e' dimostrato

### Requirement: StoreAttr con un nome qualunque

Con un nome che `verify` non conosce, `StoreAttr` su un'istanza SHALL dare l'obbligo `pre of instance.StoreAttr`, `not proved`, e dopo ogni attributo di ogni oggetto SHALL avere un valore qualunque
del suo tipo. Le variabili dei moduli SHALL restare com'erano.

#### Scenario: un attributo
- **WHEN** una proc con un parametro `str! n` costruisce `c`, esegue `c.x := 1`, `c.StoreAttr(n, 2)` e `assert c.x = 1`
- **THEN** il rapporto contiene `pre of instance.StoreAttr not proved` e l'`assert` e' `not proved`

#### Scenario: una variabile del modulo
- **WHEN** una proc esegue `g := 1`, con `g` una variabile `int` del modulo, poi `c.StoreAttr(n, 2)` e `assert g = 1`
- **THEN** l'`assert` e' dimostrato

#### Scenario: modifies
- **WHEN** un metodo con `modifies this.x` esegue `this.StoreAttr(n, 2)`
- **THEN** `modifies of` quel metodo e' `not proved`

### Requirement: AttrType in verify

`AttrType` su un'istanza SHALL non avere effetti e SHALL avere l'obbligo `pre of instance.AttrType`, `refuted` per un nome certamente di un membro che non e' un attributo e `not proved` per un
nome che `verify` non conosce. Un nome costante che manca SHALL dare l'obbligo `member <x> of C`.

#### Scenario: un metodo
- **WHEN** una proc esegue `var C c := C()` e `? c.AttrType("m")`, con `m` un metodo di `C`
- **THEN** il rapporto contiene `pre of instance.AttrType refuted`
