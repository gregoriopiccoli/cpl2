## ADDED Requirements

### Requirement: Descrizione del modulo os

`builtin module os` SHALL essere un'intestazione ammessa, e `nativi/os.cpl` SHALL descrivere ogni firma e costante del modulo. Un sorgente normale di nome `os` SHALL dare la stessa nota degli altri moduli interni.

#### Scenario: sorgente con il nome del modulo
- **WHEN** si compila un `os.cpl` senza intestazione
- **THEN** il compilatore scrive `note: 'os' is a built-in module: import os never reads this file`
