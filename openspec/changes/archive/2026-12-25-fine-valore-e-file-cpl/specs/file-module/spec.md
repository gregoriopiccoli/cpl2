## MODIFIED Requirements

### Requirement: Save e Retrieve di File

Un `File` SHALL avere i metodi `Save(value)`, `Retrieve(any fallback)`, `SaveTerm()` e `RetrieveTerm()`, che scrivono e leggono valori e fine di un gruppo
nel formato della capability `value-serialization`.

#### Scenario: giro su disco
- **WHEN** il programma salva `{"a": 1}` con `Save` su un `File` aperto in `"w"`, chiude, riapre in `"r"` ed esegue `? f.Retrieve()`
- **THEN** stampa `{a:1}`
