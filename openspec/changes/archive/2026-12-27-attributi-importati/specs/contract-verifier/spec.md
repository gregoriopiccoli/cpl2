## ADDED Requirements

### Requirement: Attributi delle classi importate

Di un attributo di una classe di un modulo letto, o ereditato da una sua classe, `verify` SHALL usare il tipo dichiarato. Leggerlo SHALL NOT contare come codice sconosciuto. Un `T!` con un valore iniziale SHALL essere non nil solo come ipotesi (`proved assuming attributes`).

#### Scenario: concatenare un attributo
- **WHEN** `nome` e' un `tui.Field` e si scrive `var str s := "Ciao " + nome.text`
- **THEN** l'obbligo `operand` e' `proved assuming attributes` e `type of s` e' `proved`

#### Scenario: attributo senza valore iniziale
- **WHEN** `c.vuoto` e' dichiarato `var str! vuoto` in un altro modulo e si scrive `var str! b := c.vuoto`
- **THEN** `type of b` e' `not proved`

### Requirement: Scritture su attributi importati

Assegnare un attributo di una classe importata SHALL dare l'obbligo `type of <attributo>` con il tipo dichiarato, e poi contare come codice sconosciuto.

#### Scenario: tipo sbagliato
- **WHEN** `nome` e' dichiarato `var str!` in un altro modulo e si scrive `c.nome := 5`
- **THEN** `type of nome` e' `refuted`

### Requirement: Attributi di tipo unione

Un attributo di tipo unione SHALL valere una delle sue alternative, o nil se il tipo lo ammette.

#### Scenario: int o str
- **WHEN** `v` e' dichiarato `var int|str v` e si scrive `var int|str m := u.v`
- **THEN** `type of m` e' `proved`
