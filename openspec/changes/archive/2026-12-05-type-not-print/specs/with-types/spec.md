## MODIFIED Requirements

### Requirement: nil e il tipo con with
Un `with` senza `!` SHALL accettare `nil` se lo accetta il tipo base, valutando il predicato
con `this = nil`. Un tipo `T! with ...` SHALL rifiutare `nil` prima del predicato.

#### Scenario: nil accettato dal tipo base
- **WHEN** con `--typecheck` il programma esegue `var int with true x := nil`
- **THEN** l'assegnazione riesce e `x` vale `nil`

#### Scenario: nil rifiutato da not
- **WHEN** con `--typecheck` il programma esegue `var int not with true x := nil`
- **THEN** l'assegnazione fallisce e il predicato non viene eseguito

#### Scenario: predicato su nil
- **WHEN** con `--typecheck` il programma esegue `var int with this>0 x := nil`
- **THEN** la verifica del tipo base riesce e la valutazione del predicato su `nil` fallisce con
  un errore a runtime

### Requirement: Stampa del tipo con with
La rappresentazione testuale di un tipo con `with` SHALL essere `<base> with(...)`, con il
`!` subito dopo il tipo base quando c'e' (`int! with(...)`).

#### Scenario: tipo semplice
- **WHEN** il programma esegue `type int with this>0 positivo` e poi `? positivo`
- **THEN** stampa `int with(...)`

#### Scenario: tipo con not
- **WHEN** il programma esegue `type int not with true positivo` e poi `? positivo`
- **THEN** stampa `int! with(...)`
