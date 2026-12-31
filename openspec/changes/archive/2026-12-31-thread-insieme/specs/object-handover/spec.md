## ADDED Requirements

### Requirement: Un valore const si legge insieme
Un valore congelato da `const` SHALL poter essere letto da piu' thread nello stesso momento: elementi, attributi, metodi puri, `Print`, `for each`.

#### Scenario: un'istanza
- **WHEN** `const punto P := punto(1, 2)` e quattro thread chiamano mille volte un metodo puro di `P` e ne leggono gli attributi
- **THEN** tutti ricevono gli stessi valori
