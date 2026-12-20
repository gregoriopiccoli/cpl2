## ADDED Requirements

### Requirement: L'obbligo for

All'inizio di ogni `for` (e di un quantificatore su un intervallo) `verify` SHALL dare l'obbligo
`for <i>`: inizio, fine e passo sono interi e il passo e' positivo con `to`, negativo con `downto`.
Alla fine di ogni giro SHALL dare lo stesso obbligo sulla variabile, che deve essere ancora un intero.

#### Scenario: passo nullo
- **WHEN** una `proc p(int! n)` esegue `for int i := 1 to 10 step n` con un corpo qualunque
- **THEN** il rapporto contiene `for i refuted` con controesempio `n = 0` (o un valore negativo)

#### Scenario: passo protetto
- **WHEN** una `proc q(int! n)` ha `pre n > 0` ed esegue `for int i := 1 to 10 step n`, e si verifica con `--all`
- **THEN** l'obbligo `for i` all'inizio del ciclo e' `proved`

#### Scenario: la variabile resa nil
- **WHEN** una `proc r()` esegue `var any i` e poi `for i := 1 to 3` con nel corpo `i := nil`
- **THEN** il rapporto contiene un obbligo `for i` non dimostrato al test del ciclo

### Requirement: L'obbligo for each

All'inizio di ogni `for each` (e di una comprensione o di un quantificatore su una collezione)
`verify` SHALL dare l'obbligo `for each`: ogni collezione e' un array, un dict, una tupla o un enum.
L'obbligo SHALL essere confutato solo quando il genere del valore e' noto e non e' iterabile, e mai
dimostrato quando e' ignoto.

#### Scenario: un intero
- **WHEN** una `proc s(int! n)` esegue `for each int v in n`
- **THEN** il rapporto contiene `for each refuted`

#### Scenario: un array
- **WHEN** una `proc t(array[int]! a)` esegue `for each int v in a`, e si verifica con `--all`
- **THEN** il rapporto non contiene `for each` (vale per costruzione)

#### Scenario: un valore di genere ignoto
- **WHEN** una `proc u(any x)` esegue `for each any v in x.Elementi()` (il risultato di un metodo, di genere ignoto)
- **THEN** l'obbligo `for each` e' `not proved`

### Requirement: Chiave e lunghezze nel for each

Con una variabile di chiave l'obbligo `for each` SHALL richiedere che la collezione non sia una
tupla ne' un enum; nel `for each` parallelo SHALL richiedere che le due collezioni abbiano la stessa
lunghezza, decisa quando entrambe sono letterali appena costruiti, altrimenti `not proved`.

#### Scenario: chiave di una tupla
- **WHEN** una `proc w()` esegue `for each int v, int k in |1, 2|`
- **THEN** il rapporto contiene `for each refuted`

#### Scenario: lunghezze diverse
- **WHEN** il modulo esegue `var any k, v`, poi `var any d := {k: v for each k:v in [1, 2] : [3]}`
- **THEN** il rapporto contiene `for each refuted`
