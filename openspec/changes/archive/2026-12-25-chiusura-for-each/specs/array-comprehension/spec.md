## ADDED Requirements

### Requirement: Chiusura di una array comprehension

Una array comprehension SHALL accettare `while` e `until` come il `for each`. L'elemento che rende falso `while` SHALL non essere nel risultato; `until` SHALL
essere valutato dopo aver aggiunto l'elemento.

#### Scenario: while
- **WHEN** viene valutato `[v * v for each int v in [1,2,9,3] while v < 5]`
- **THEN** il risultato e' `[1,4]`

#### Scenario: until
- **WHEN** viene valutato `[v for each int v in [1,2,9,3] until v > 5]`
- **THEN** il risultato e' `[1,2,9]`
