## REMOVED Requirements

### Requirement: MOD e IDIV restano operazioni intere
**Reason**: `mod` vale anche fra `float`.
**Migration**: i due requisiti nuovi, uno per `mod` e uno per `div`.

## ADDED Requirements

### Requirement: MOD con un float
`MOD` con almeno un operando `float` e l'altro numero SHALL dare un `float`: il resto della divisione troncata verso zero, con il segno del primo operando. Con divisore zero SHALL seguire IEEE e dare un `nan`.

#### Scenario: resti
- **WHEN** si esegue `? 7.5 mod 2, " ", -7.5 mod 2, " ", 7 mod 2.5`
- **THEN** stampa `1.5 -1.5 2.0`

#### Scenario: operando non numerico
- **WHEN** si esegue `? 7.5 mod "a"`
- **THEN** l'esecuzione termina con un errore di runtime

### Requirement: IDIV resta un'operazione intera
`IDIV` con almeno un operando `float` SHALL interrompere il programma con un errore di runtime.

#### Scenario: Divisione intera con un float a destra
- **WHEN** viene eseguito il programma `? 5 div 2.0`
- **THEN** l'esecuzione termina con un errore di runtime e non stampa alcun valore per quella riga
