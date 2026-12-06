# error-type Specification

## Purpose
Il tipo `error`: la forma di ogni eccezione in volo, con valore lanciato, messaggio e posizione;
gli errori a runtime sono `error` senza valore.

## Requirements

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
- **THEN** stampa `divisione intera per zero`

### Requirement: I metodi di error
Un `error` SHALL avere i metodi `Value()` (il valore lanciato, `nil` per un errore a runtime),
`Message()` (`str`: il messaggio), `Module()` (`str`: il modulo dove è nato) e `Line()` (`int`: la
riga dove è nato, `0` se sconosciuta).

#### Scenario: errore a runtime
- **WHEN** nel modulo `m` alla riga 4 `? 1 div 0` è preso da `catch (error e)` che stampa `e.Value()`, `e.Module()`, `e.Line()`
- **THEN** stampa `nil`, `m`, `4`

#### Scenario: valore lanciato
- **WHEN** `raise("x")` è preso da `catch (error e)` che stampa `e.Value()` e `e.Message()`
- **THEN** stampa `x` e `x`
