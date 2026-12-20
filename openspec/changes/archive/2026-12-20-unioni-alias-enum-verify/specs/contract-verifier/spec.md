## ADDED Requirements

### Requirement: type of x per le unioni

Un'unione le cui alternative sono tutte tipi modellati SHALL essere un tipo modellato per `type of
x`: un valore la soddisfa se soddisfa un'alternativa con le regole dell'assegnazione, e
un'unione con `!` (scritta con un alias: `type int|str ns`, poi `ns!`) esclude nil. Una scrittura in uno slot di un'unione modellata SHALL non avere gli effetti di una
chiamata.

#### Scenario: un float in int|str
- **WHEN** una `proc p(float! x)` esegue `var int|str u := x`
- **THEN** il rapporto contiene `type of u refuted`

#### Scenario: un int in float|str
- **WHEN** una `proc q(int! n)` esegue `var float|str u := n`, poi `assert (u is float)`, e si verifica con `--all`
- **THEN** il rapporto non contiene `type of u` (vale per costruzione) e l'`assert` e' `proved` (l'int e' promosso)

#### Scenario: nil in un'unione con il punto esclamativo
- **WHEN** il modulo dichiara `type int|str ns` e una `proc r(int i)` esegue `var ns! u := i`
- **THEN** il rapporto contiene `type of u refuted` con controesempio `i = nil`

#### Scenario: un'alternativa non modellata
- **WHEN** il modulo dichiara `type int with this > 0 pos` e una `proc s(any x)` esegue `var pos|str u := x`
- **THEN** il rapporto non contiene obblighi `type of u`

### Requirement: type of x per gli alias

Un alias `type <tipo> <nome>` del modulo SHALL essere risolto al suo tipo ovunque il nome sia usato
come tipo, nelle unita' del modulo e nelle sue func.

#### Scenario: alias di un array
- **WHEN** il modulo dichiara `type array[int] ia` e una `proc t(str! s)` esegue `var ia v := s`
- **THEN** il rapporto contiene `type of v refuted`

#### Scenario: alias come parametro
- **WHEN** una `proc u(ia a)` esegue `var array[int] b := a` e si verifica con `--all`
- **THEN** l'obbligo `type of b` e' `proved`

### Requirement: type of x per gli enum del modulo

Un enum del modulo SHALL essere un tipo modellato i cui valori sono i suoi valori dichiarati;
leggere un valore (`colore.rosso`) SHALL non avere effetti.

#### Scenario: un intero in un enum
- **WHEN** il modulo dichiara `enum colore rosso, verde` e una `proc v(int! n)` esegue `var colore c := n`
- **THEN** il rapporto contiene `type of c refuted`

#### Scenario: un valore dell'enum
- **WHEN** una `proc w()` esegue `var colore! c := colore.verde`, poi `assert (c is colore)`, e si verifica con `--all`
- **THEN** il rapporto non contiene `type of c` e l'`assert` e' `proved`

### Requirement: is e switch type per tipi base, enum, unioni e alias

`is` e `switch type` SHALL essere decisi con le regole di `is` (nil appartiene solo ad `any`,
nessuna promozione) anche per i tipi base, gli enum, le unioni e gli alias, senza gli effetti di una
chiamata.

#### Scenario: un int non e' un float
- **WHEN** una `proc x(int! n)` esegue `assert not (n is float)` e si verifica con `--all`
- **THEN** l'obbligo `assert` e' `proved`

#### Scenario: un'unione
- **WHEN** il modulo dichiara `type int|str ns` e una `proc y(str! s)` esegue `assert (s is ns)` e si verifica con `--all`
- **THEN** l'obbligo `assert` e' `proved`
