## MODIFIED Requirements

### Requirement: Built-in puri

I built-in SHALL essere puri, tranne `typecheck`, le funzioni dei moduli nativi `time`, `file`, `socket` e `ipc`,
i costruttori `file.File()` e `socket.Socket()`, i metodi di `File` e `Socket` e `StoreAttr` delle istanze. I metodi che modificano un contenitore
(`Append`, `Insert`, `Remove`, `Clear`) SHALL restare puri: la modifica degli oggetti non è
controllata in questa versione.

#### Scenario: tempo
- **WHEN** un `assert` chiama `time.Milliseconds()`
- **THEN** a runtime è l'errore `Milliseconds is not pure`

#### Scenario: attributi per nome
- **WHEN** una func `pure` con un parametro `C! c` chiama `c.LoadAttr("x")` e poi `c.StoreAttr("x", 1)`
- **THEN** la prima chiamata riesce e la seconda è l'errore `StoreAttr is not pure`
