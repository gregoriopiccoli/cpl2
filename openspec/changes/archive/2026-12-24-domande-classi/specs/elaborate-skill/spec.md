## ADDED Requirements

### Requirement: Una classe con una frase vaga

Davanti al `-?` di una classe, se la frase e il codice che la usa non dicono quali operazioni servono, la skill SHALL far chiedere all'utente l'interfaccia prima
di scrivere, invece di inventarla.

#### Scenario: vettore senza operazioni
- **WHEN** l'utente chiede di svolgere `-? "vettore di float di dimensioni fisse"` e nessun codice usa la classe
- **THEN** l'agente chiede quali operazioni servono e non scrive ancora la classe
