## ADDED Requirements

### Requirement: Descrizione del modulo zip

`builtin module zip` SHALL essere un'intestazione ammessa, e `nativi/zip.cpl` SHALL descrivere ogni firma e costante del modulo. Un sorgente normale di nome `zip` SHALL dare la stessa nota degli altri moduli interni.

#### Scenario: sorgente con il nome del modulo
- **WHEN** si compila un `zip.cpl` senza intestazione
- **THEN** il compilatore scrive `note: 'zip' is a built-in module: import zip never reads this file`
