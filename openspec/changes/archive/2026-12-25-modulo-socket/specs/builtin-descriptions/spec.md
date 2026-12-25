## ADDED Requirements

### Requirement: Descrizione del modulo socket

`builtin module socket` SHALL essere un'intestazione ammessa, e `nativi/socket.cpl` SHALL descrivere ogni firma del modulo. Un sorgente normale di nome `socket` SHALL dare la stessa nota degli altri moduli interni.

#### Scenario: sorgente con il nome del modulo
- **WHEN** si compila un `socket.cpl` senza intestazione
- **THEN** il compilatore scrive `note: 'socket' is a built-in module: import socket never reads this file`

## MODIFIED Requirements

### Requirement: Intestazione di un modulo interno
Un sorgente la cui prima istruzione è `builtin module <nome>` SHALL descrivere il modulo interno `<nome>`,
scritto in C++ nell'interprete. `<nome>` SHALL essere `builtin`, `file`, `math`, `socket` o `time`; un altro nome SHALL
essere l'errore `'<nome>' is not a builtin module`. L'intestazione dopo un'altra istruzione SHALL essere
l'errore `'builtin module' must be the first statement`.

#### Scenario: descrizione di math
- **WHEN** si compila un sorgente con `builtin module math` e `func float Sqrt(float! x) pure native`
- **THEN** il compilatore non segnala errori ed esce con 0

#### Scenario: il modulo builtin
- **WHEN** un sorgente comincia con commenti, una riga vuota e poi `builtin module builtin`
- **THEN** l'intestazione è accettata

#### Scenario: nome inesistente
- **WHEN** un sorgente comincia con `builtin module matematica`
- **THEN** la compilazione fallisce con `'matematica' is not a builtin module`

#### Scenario: intestazione in ritardo
- **WHEN** un sorgente contiene `var int i` e poi `builtin module math`
- **THEN** la compilazione fallisce con `'builtin module' must be the first statement`

### Requirement: Nota per un sorgente con il nome di un modulo interno
Compilando un sorgente senza intestazione il cui nome base è `file`, `math`, `socket` o `time`, il compilatore SHALL
scrivere su stderr `note: '<nome>' is a built-in module: import <nome> never reads this file`. La nota SHALL
NOT contare fra gli errori, e il `.pcd` SHALL essere scritto come sempre.

#### Scenario: un math.cpl dell'utente
- **WHEN** si compila un `math.cpl` che contiene solo `? 1`
- **THEN** la nota è su stderr, il compilatore esce con 0 e `math.pcd` è scritto
