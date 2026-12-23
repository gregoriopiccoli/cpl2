## MODIFIED Requirements

### Requirement: Gli slot di tipi non modellati
Le scritture in slot di altri tipi (unioni, alias, classi di altri moduli, e i tipi `with` che
`verify` non modella: dentro un'unione o un contenitore, di altri moduli, attributi) SHALL NOT dare
obblighi di tipo: lo slot prende un valore qualunque, con gli effetti di una chiamata. Un valore che
`verify` non conosce (opaco) scritto in uno slot modellato dà un obbligo `not proved`.

#### Scenario: valore opaco
- **WHEN** si verifica `var str s := "a"` seguito da `var int n := s.At("a")`
- **THEN** l'obbligo `type of n` è `not proved`

#### Scenario: uno slot di un'unione
- **WHEN** si verifica `var int|str u := 1` seguito da `assert u = 1`
- **THEN** non c'è un obbligo `type of u` e l'`assert` è `not proved`

## ADDED Requirements

### Requirement: Un tipo with conserva la base e il predicato
Un tipo `with` del modulo, dichiarato con `type <base> with <predicato> <nome>` o scritto direttamente
nel tipo di un parametro, di una variabile o del risultato, SHALL essere per `verify` la sua base più
il suo predicato, non un tipo sconosciuto.

#### Scenario: la base esclude nil
- **WHEN** `type int! with this>=0 pos` e `func int f(pos i)` ha `result := i + 1`
- **THEN** l'obbligo `operand` della riga è `proved`

### Requirement: Come si valuta il predicato
Il predicato di un tipo `with` SHALL valere con `this` uguale al valore e con i nomi del modulo
visibili. Come nell'interprete, si valuta solo se la base accetta il valore, e un errore durante la
valutazione conta come predicato falso. Un predicato che esegue codice che `verify` non modella SHALL
dare un risultato sconosciuto (approssimato).

#### Scenario: il predicato legge una variabile del modulo in una proc
- **WHEN** `var int lim := 5`, `type int! with this<lim sotto` e una proc esegue `var sotto s := 7`
- **THEN** l'obbligo `type of s` è `not proved` (nella proc `lim` è una variabile del modulo, un valore qualunque)

#### Scenario: il predicato legge una variabile del modulo nel codice del modulo
- **WHEN** con le stesse dichiarazioni il codice del modulo esegue `var sotto s := 7`
- **THEN** l'obbligo `type of s` è `refuted` (`lim` vale 5)

### Requirement: Il tipo with come ipotesi
Un parametro di tipo `with` all'ingresso di un'unità, una variabile del modulo di tipo `with` letta in
una funzione e il risultato di tipo `with` di una chiamata risolta SHALL valere base e predicato: con
`-c` l'interprete li ha controllati. In particolare, un controesempio SHALL NOT dare a un parametro
`with` un valore che la sua base rifiuta.

#### Scenario: il post di pf.cpl
- **WHEN** `type int! with this>=0 pos` e `func int f(pos i)` ha `post result>=0` e `result:=i`
- **THEN** il `post` è `proved` e non c'è nessun obbligo `refuted` nella func

#### Scenario: il risultato di una chiamata risolta
- **WHEN** `func pos g(int! k)` e una proc esegue `assert g(3) >= 0`
- **THEN** l'`assert` è `proved`

### Requirement: Il tipo with come obbligo
Una scrittura in uno slot di tipo `with` (`var`, assegnazione, argomento di una chiamata risolta,
`result :=`, e `type of result` alla fine di una func con risultato `with`) SHALL dare l'obbligo `type
of x` su base e predicato: `refuted` quando la base rifiuta il valore o il predicato è falso, `not
proved` quando il predicato non si decide.

#### Scenario: un argomento negativo
- **WHEN** `func int f(pos i)` e una proc esegue `? f(-1)`
- **THEN** l'obbligo `type of i` della riga è `refuted`

#### Scenario: una variabile del tipo with
- **WHEN** una proc con parametro `int! n` esegue `var pos x := n`
- **THEN** l'obbligo `type of x` è `refuted` con un controesempio in cui `n` è negativo

#### Scenario: il risultato
- **WHEN** `func pos g(int! k)` ha `result := k`
- **THEN** l'obbligo `type of result` è `refuted` con un controesempio in cui `k` è negativo

#### Scenario: nil in un with che lo ammette
- **WHEN** `type int with this>0 pz` e una proc esegue `var pz y := nil`
- **THEN** l'obbligo `type of y` è `refuted`: il predicato con `this` nil fallisce come nell'interprete (`the left operand of > is nil`)

### Requirement: is e switch type con un tipo with
`is` e `switch type` con un tipo `with` del modulo SHALL decidere con la base, secondo le regole di
`is` (`nil` solo in `any`), e con il predicato, senza gli effetti di una chiamata quando il predicato
non esegue codice opaco.

#### Scenario: is con un tipo with
- **WHEN** una proc con parametro `int! n` ha `pre n > 3` ed esegue `assert (n is pos)`
- **THEN** l'`assert` è `proved`
