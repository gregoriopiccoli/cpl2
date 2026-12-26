## ADDED Requirements

### Requirement: I valori degli enum

`verify` SHALL decidere `=`, `<>` e `switch` fra due valori dello stesso enum quando li conosce, anche dopo
la fusione di due rami. Un valore sconosciuto SHALL essere uno di quelli dichiarati dall'enum. Due valori
di enum diversi SHALL essere diversi.

#### Scenario: due valori diversi
- **WHEN** il modulo dichiara `enum colore rosso, verde, blu` e una proc esegue `assert colore.rosso = colore.blu`
- **THEN** l'`assert` e' `refuted`

#### Scenario: l'ultimo caso di uno switch
- **WHEN** una proc con `colore! k` ha uno `switch k` con `case colore.rosso`, `case colore.verde` e un `else` con `assert k = colore.blu`
- **THEN** con `--all` l'`assert` e' `proved`

#### Scenario: dopo un if
- **WHEN** `k` vale `colore.rosso`, poi `if b` gli assegna `colore.verde`, poi c'e' `assert (k = colore.verde) = b`
- **THEN** con `--all` l'`assert` e' `proved`

### Requirement: Il valore di un enum nel controesempio

Nel controesempio un ingresso di un enum di cui l'obbligo usa il valore SHALL essere scritto con l'enum e il
valore, e l'interprete con quel valore SHALL fallire nel punto dell'obbligo.

#### Scenario: un parametro
- **WHEN** una proc con `colore! k` esegue `assert k <> colore.blu`
- **THEN** il rapporto contiene `refuted` e `counterexample: k = colore.blu`

### Requirement: Una costante del modulo di un enum

Una costante del modulo il cui valore e' un valore di un enum SHALL essere letta nelle func e nelle proc con
quel valore, anche da un altro modulo letto, come le costanti intere.

#### Scenario: la costante
- **WHEN** il modulo dichiara `const colore PRIMO := colore.rosso` e una proc esegue `assert PRIMO = colore.rosso`
- **THEN** con `--all` l'`assert` e' `proved`

### Requirement: Gli argomenti di Init

Una costruzione `C(args)`, con `C` una classe non generica del modulo, SHALL dare gli obblighi di una
chiamata risolta di `Init`: `arguments of C.Init`, `type of` ogni parametro e `pre of C.Init`.

#### Scenario: un pre falso
- **WHEN** `Init(colore! k, int! g := 1)` ha `pre g > 0` e una proc esegue `Lampada(colore.verde, 0)`
- **THEN** il rapporto contiene `pre of Lampada.Init refuted`

#### Scenario: un parametro che non c'e'
- **WHEN** `Init` ha solo il parametro `k` e una proc esegue `B(z := 2)`
- **THEN** il rapporto contiene `arguments of B.Init refuted` e `error: parameter 'z' not found calling Init`

### Requirement: La costruzione eseguita

L'oggetto costruito SHALL avere gli attributi che gli danno gli inizializzatori (prima quelli delle basi) e
poi `Init`, con gli argomenti passati. Se il loro codice non si puo' seguire (un ciclo, un `try`, una
chiamata sconosciuta) la costruzione SHALL avere gli effetti di una chiamata, e l'oggetto SHALL restare
un'istanza esatta di `C`.

#### Scenario: un attributo scritto da Init
- **WHEN** `Init(colore! k)` esegue `c := k`, la classe ha `with c = colore.verde Accesa` e una proc esegue `var Lampada l := Lampada(colore.verde)` e `assert (l is Lampada.Accesa)`
- **THEN** con `--all` l'`assert` e' `proved`

#### Scenario: Init con un ciclo
- **WHEN** `Init(int! k)` assegna `n := k` dentro un `for`, e una proc esegue `var Conta c := Conta(5)` e `assert c.n = 5`
- **THEN** l'`assert` e' `not proved`

## MODIFIED Requirements

### Requirement: Una chiamata approssima i valori, non il percorso
Una chiamata (e ciò che conta come tale: una chiamata non risolta, `LOADX`, `SLICE`,
`LOAD_INHERITED`, un costruttore che non si può seguire...) SHALL rendere approssimati solo i valori che può
cambiare, non il percorso: il controesempio vale **supponendo che ogni chiamata precedente ritorni
normalmente**, come si suppone che ogni controllo implicito precedente passi.

#### Scenario: assert dopo una chiamata non risolta
- **WHEN** si verifica `proc f(int! a, any h)`, `h()`, `assert a > 0`, `end`
- **THEN** l'`assert` è `refuted`: la chiamata non tocca `a`

### Requirement: Le chiamate cambiano gli attributi
Dopo una chiamata risolta gli attributi con un nome che il codice chiamato può scrivere, su qualunque
oggetto, SHALL avere un valore qualunque del loro tipo, approssimato; gli altri SHALL restare com'erano.
Il codice chiamato comprende le chiamate che fa, gli invarianti e i `post` ereditati. Dopo una chiamata
che esegue codice sconosciuto SHALL cambiare ogni attributo.

#### Scenario: un attributo che la chiamata non scrive
- **WHEN** una proc costruisce `l` con `c` uguale a `colore.verde`, chiama `l.gira()` che scrive solo `giri`, poi `assert l.c = colore.verde`
- **THEN** con `--all` l'`assert` è `proved`

#### Scenario: attributo dopo una chiamata
- **WHEN** un metodo di `C` esegue `n := 1`, poi chiama una `proc q()` del modulo, poi `assert n = 1`
- **THEN** l'`assert` è `not proved`

#### Scenario: un attributo scritto dalla chiamata
- **WHEN** una proc costruisce `l`, chiama `l.gira()` che esegue `giri := giri + 1`, poi `assert l.giri = 1`
- **THEN** l'`assert` è `not proved`

#### Scenario: lo stesso oggetto con un altro nome
- **WHEN** una proc mette `l` nella variabile del modulo `salvato`, chiama una proc che esegue `salvato.c := colore.blu`, poi `assert l.c = colore.verde`
- **THEN** l'`assert` non è `proved`

#### Scenario: codice sconosciuto
- **WHEN** una proc con un parametro `any f` costruisce `l`, chiama `f(l)`, poi `assert l.c = colore.verde`
- **THEN** l'`assert` è `not proved`

### Requirement: L'invariante di classe dopo la costruzione
`verify` SHALL dare l'obbligo `invariant of C` alla fine dell'unità `C.Init` e, per una classe senza un
`Init` suo, alla riga della costruzione. Se gli inizializzatori e l'`Init` ereditato non si possono
seguire l'obbligo SHALL essere `not proved` o `proved`, mai `refuted`.

#### Scenario: valori iniziali che violano l'invariante
- **WHEN** una classe `D` senza `Init` ha `var int! x := 0` e `invariant x > 0`, e una proc esegue `var D d := D()`
- **THEN** il rapporto contiene `invariant of D refuted` sulla riga della costruzione

#### Scenario: un Init ereditato
- **WHEN** `Positiva` deriva da `Base`, che ha `Init(int! k)` con `n := k`, aggiunge `invariant n > 0`, e una proc esegue `Positiva(0)`
- **THEN** il rapporto contiene `invariant of Positiva refuted` sulla riga della costruzione
