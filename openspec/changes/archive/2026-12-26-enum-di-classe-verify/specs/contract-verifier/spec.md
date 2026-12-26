## ADDED Requirements

### Requirement: type of x per gli enum di una classe

L'enum di una classe non generica SHALL essere un tipo modellato come quello del modulo, scritto `e`
nel corpo della classe e nei metodi, `C.e` fuori, `q.C.e` da un altro modulo letto. L'enum ereditato da
una classe derivata SHALL essere lo stesso tipo. L'enum di una classe generica resta sconosciuto.

#### Scenario: un valore dell'enum in un attributo
- **WHEN** una classe `Persona` dichiara `enum sesso maschio, femmina` e `var sesso genere`, e un `with genere = sesso.maschio Uomo`
- **THEN** l'obbligo `operand` del `with` e' `proved`

#### Scenario: un intero in un attributo
- **WHEN** un metodo `cambia(int! n)` di `Persona` esegue `genere := n`
- **THEN** il rapporto contiene `type of genere refuted` e `found int, expected Persona.sesso`

#### Scenario: enum ereditato
- **WHEN** `Studente` deriva da `Persona` e una proc con `Studente.sesso! s` esegue `var Persona.sesso! t := s`, poi `assert (t is Persona.sesso)`
- **THEN** l'`assert` e' `proved`

#### Scenario: due enum con lo stesso nome
- **WHEN** il modulo e la classe `Persona` dichiarano un `enum colore`, e una proc scrive il `colore.rosso` del modulo nell'attributo `var colore occhi` di una `Persona`
- **THEN** il rapporto contiene `type of occhi refuted`
