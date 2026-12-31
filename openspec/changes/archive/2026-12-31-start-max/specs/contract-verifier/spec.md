## ADDED Requirements

### Requirement: verify e start max
`verify` SHALL dare per `start max n f(x)` gli stessi obblighi e gli stessi effetti di `start f(x)`, e in piu' l'obbligo `type of max`: `n` e' un `int` non `nil`. Se `f` e' certamente un generatore, `start of f` SHALL essere `refuted`.

#### Scenario: un massimo nil
- **WHEN** una proc con il parametro `int m` esegue `start max m f(1)`
- **THEN** `type of max` e' `refuted`, con il controesempio `m = nil`
