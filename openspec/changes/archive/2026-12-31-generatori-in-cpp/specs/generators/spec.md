## MODIFIED Requirements

### Requirement: Che cosa un generatore non puo' avere

SHALL essere errori di compilazione: `generator` su una proc, un parametro `@`, `result`, un `post` (anche con la freccia) e, nella firma, `native` e `native ...`. `native auto` SHALL essere ammesso.

#### Scenario: parametro per riferimento
- **WHEN** la firma e' `func int f(int@ x) generator`
- **THEN** l'errore e' `a generator cannot have reference parameters`

#### Scenario: result
- **WHEN** il corpo di un generatore esegue `result := 1`
- **THEN** l'errore e' `'result' cannot be used in a generator`

#### Scenario: native scritto a mano
- **WHEN** la firma e' `func int f() generator native`
- **THEN** l'errore e' `a generator cannot be 'native'`
