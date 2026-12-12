# Spec Delta

## MODIFIED Requirements

### Requirement: Obblighi sugli operandi nil
Un operando di `+ - * / div mod`, del meno unario o di `< <= > >=` che può essere `nil` (uno slot
`int` o `bool` senza `!`) SHALL dare un obbligo `operand`: l'operazione su `nil` è un errore
runtime. Lo stesso per la condizione non bool di `if`/`while`/`not`/`and`/`or` e per `=`/`<>` con
le regole dell'interprete: con almeno un operando `nil` il confronto è sempre definito e non dà
obblighi; fra un int o un bool e un valore di un altro tipo non nil è un errore.

#### Scenario: parametro int senza !
- **WHEN** si verifica `func int inc(int x)` con il corpo `result := x + 1`
- **THEN** l'obbligo `operand` è `refuted` con `counterexample: x = nil`

#### Scenario: escluso dal pre
- **WHEN** la funzione ha `pre x <> nil and x < 9223372036854775807`
- **THEN** tutti i suoi obblighi sono `proved`

#### Scenario: confronto con nil
- **WHEN** si verifica `func bool vuoto(int x)` con il corpo `result := x = nil`
- **THEN** non c'è nessun obbligo `operand`
