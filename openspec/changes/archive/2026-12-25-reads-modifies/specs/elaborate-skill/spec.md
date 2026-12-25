## ADDED Requirements

### Requirement: Le liste le riempie il comando

La skill SHALL riempire `reads ?` e `modifies ?` con `elaborate --effects`, senza scrivere le liste a mano, e SHALL riferire il motivo di quelle rimaste.

#### Scenario: lista rimasta
- **WHEN** il comando lascia un `modifies ?`
- **THEN** la skill riporta la riga e il motivo
