## ADDED Requirements

### Requirement: I generatori non si traducono

Il corpo di un generatore SHALL non essere tradotto in C++: `native auto` sulla sua firma SHALL essere un errore di compilazione, e con `native auto` sul modulo o sulla classe SHALL
restare interpretato. Una func che consuma un generatore SHALL poter essere tradotta.

#### Scenario: module native auto
- **WHEN** un modulo `native auto` ha un generatore e una func che lo scorre con `for each`
- **THEN** la libreria contiene solo la func, e il risultato e' quello dell'interprete
