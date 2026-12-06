## MODIFIED Requirements

### Requirement: Un confronto con un operando non data e' un errore

Un operatore di confronto applicato a una data e a un valore che non e' una data ne' un
`datetime` SHALL interrompere il programma con un errore di runtime, senza produrre un valore
booleano. Con un `datetime` la data vale la sua mezzanotte.

#### Scenario: Data a sinistra

- **WHEN** viene eseguito `? (#20261011# = 20261011)`
- **THEN** l'esecuzione fallisce con un errore di runtime e non stampa un valore per quella riga

#### Scenario: Data a destra

- **WHEN** viene eseguito `? (20261011 = #20261011#)`
- **THEN** l'esecuzione fallisce con un errore di runtime e non stampa un valore per quella riga
