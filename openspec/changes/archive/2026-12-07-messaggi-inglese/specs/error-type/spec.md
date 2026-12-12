# Spec Delta

## MODIFIED Requirements

### Requirement: Il tipo error
`error` SHALL essere un nome predefinito (come i built-in, si può nascondere con una dichiarazione)
il cui valore è un tipo: si usa in `catch (error e)`, nei tipi delle dichiarazioni e in `is`. Un
valore `error` SHALL stare solo nel tipo `error` (e in `any`), e `print()` SHALL dare il suo
messaggio.

#### Scenario: is
- **WHEN** un `catch (error e)` esegue `? is(e, error)` e `? is(5, error)`
- **THEN** stampa `true` e `false`

#### Scenario: stampa
- **WHEN** un `catch (error e)` preso da `1 div 0` esegue `? e`
- **THEN** stampa `integer division by zero`
