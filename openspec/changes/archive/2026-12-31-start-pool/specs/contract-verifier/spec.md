## ADDED Requirements

### Requirement: verify e start pool
`verify` SHALL dare per `start pool n f(x)` gli stessi obblighi e gli stessi effetti di `start f(x)`, e in piu' `type of pool` (`n` e' un `int` non `nil`) e `pre of start pool` (`n` e' almeno 1). Se `f` e' certamente un generatore, `start of f` SHALL essere `refuted`.

#### Scenario: nessun posto
- **WHEN** una proc con il parametro `int! m` esegue `start pool m f(1)`
- **THEN** `pre of start pool` e' `refuted`, con un controesempio in cui `m` e' minore di 1

#### Scenario: un generatore
- **WHEN** `g` e' un generatore del modulo e si esegue `start pool 3 g(1)`
- **THEN** `start of g` e' `refuted`
