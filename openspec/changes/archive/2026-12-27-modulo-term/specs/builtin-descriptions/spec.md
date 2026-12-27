## ADDED Requirements

### Requirement: Descrizione del modulo term

`builtin module term` SHALL essere un'intestazione ammessa, e `nativi/term.cpl` SHALL descrivere ogni firma del modulo. Un sorgente normale di nome `term` SHALL dare la stessa nota degli altri moduli interni.

#### Scenario: sorgente con il nome del modulo
- **WHEN** si compila un `term.cpl` senza intestazione
- **THEN** il compilatore scrive `note: 'term' is a built-in module: import term never reads this file`
