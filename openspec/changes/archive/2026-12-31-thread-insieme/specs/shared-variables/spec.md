## ADDED Requirements

### Requirement: own su variabili diverse
Due `own` che non hanno variabili in comune SHALL poter essere eseguiti nello stesso momento da thread diversi, e SHALL NOT farsi aspettare.

#### Scenario: due contatori
- **WHEN** un thread tiene `own a` durante un calcolo lungo e un altro esegue `own b`
- **THEN** il secondo esegue il corpo senza aspettare il primo
