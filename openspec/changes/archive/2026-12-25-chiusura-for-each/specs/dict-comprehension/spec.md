## ADDED Requirements

### Requirement: Chiusura di una dict comprehension

Una dict comprehension SHALL accettare `while` e `until`, in tutte e due le forme, con le regole della array comprehension. Se una visita parallela si chiude
prima della fine della collezione piu' corta, la lunghezza diversa SHALL non essere un errore.

#### Scenario: visita parallela chiusa prima
- **WHEN** viene valutato `{k: v for each str k : int v in ["a","b"] : [1,2,3] until v = 1}`
- **THEN** il risultato e' `{"a":1}`
