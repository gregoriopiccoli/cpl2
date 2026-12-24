## ADDED Requirements

### Requirement: La skill e i tipi ?

La skill SHALL far sostituire i `?` a `elaborate --types` e non a mano, e riferire quelli rimasti con il loro motivo.

#### Scenario: richiesta dell'utente
- **WHEN** l'utente chiede di dedurre i tipi di un sorgente
- **THEN** la skill lancia `elaborate --types` e non cambia da se' le dichiarazioni
