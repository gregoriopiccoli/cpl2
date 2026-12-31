## ADDED Requirements

### Requirement: Canali in verify
`verify` SHALL conoscere il tipo degli elementi di un canale: un valore letto e' del tipo dell'elemento, e uno spedito dal tipo sbagliato SHALL essere segnalato. Le operazioni su un canale SHALL non far dimenticare le variabili del programma, tranne il contenuto del valore spedito.

#### Scenario: un elemento non nil
- **WHEN** `for each int! x in c` scorre un `channel[int!]! c` e il corpo esegue `? x + 1`
- **THEN** nessun operando nil e' segnalato

#### Scenario: una variabile dopo Next
- **WHEN** si esegue `n := 1`, poi `c.Next()`, poi `assert n = 1` con `n` variabile di modulo non `shared`
- **THEN** l'`assert` e' dimostrato
