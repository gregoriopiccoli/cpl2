# print-statement Specification

## Purpose
Fissa l'istruzione `??`, che stampa come `?` senza andare a capo: dove si riconosce e dove non e' ammessa.

## Requirements

### Requirement: ?? stampa senza andare a capo

L'istruzione `?? e1, ..., en` SHALL calcolare tutte le espressioni e poi stamparle una dopo l'altra come `?`, senza
aggiungere un fine riga. Il testo SHALL essere scritto subito sullo standard output.

#### Scenario: una riga composta in un ciclo
- **WHEN** si esegue `for int i := 1 to 3`, `?? i, " "`, `end`, `? "fine"`
- **THEN** l'output e' la sola riga `1 2 3 fine`

#### Scenario: errore in un'espressione
- **WHEN** si esegue `?? "a", 1 div 0`
- **THEN** non si stampa niente e l'errore e' `integer division by zero`

### Requirement: ?? solo a inizio istruzione

`??` SHALL essere la stampa solo come inizio di un'istruzione; altrove ogni `?` resta il tipo `any`.

#### Scenario: il tipo any
- **WHEN** si esegue `var array[?] a := [1]`
- **THEN** la dichiarazione vale come `var array[any] a := [1]`

### Requirement: ?? non e' ammessa in una func pure

Nel corpo di una func o proc `pure`, `??` SHALL essere l'errore `'??' cannot be used in a pure func`, nella sua posizione.

#### Scenario: func pura
- **WHEN** il corpo di una func `pure` contiene `?? 1`
- **THEN** il compilatore segnala `'??' cannot be used in a pure func`
