## ADDED Requirements

### Requirement: start di un generatore in verify
`verify` SHALL dare l'obbligo `start of g` anche per un generatore, e SHALL considerare il risultato un canale non nil con il tipo dichiarato dal generatore.

#### Scenario: una variabile di modulo
- **WHEN** il corpo di `g` legge la variabile di modulo `n`, non `shared`, e si esegue `start g()`
- **THEN** `start of g` e' `refuted`

#### Scenario: il tipo
- **WHEN** `g` e' un generatore di `int` e si esegue `var channel[str] c := start g()`
- **THEN** `type of c` e' `refuted`
