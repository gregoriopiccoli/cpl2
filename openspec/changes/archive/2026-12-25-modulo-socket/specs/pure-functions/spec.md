## ADDED Requirements

### Requirement: Il modulo socket non e' puro

Le funzioni del modulo `socket` e i metodi di `Socket` SHALL non essere puri.

#### Scenario: in una func pura
- **WHEN** una func `pure` chiama `socket.GetHost()`
- **THEN** l'errore a runtime e' `GetHost is not pure`

## MODIFIED Requirements

### Requirement: Built-in puri

I built-in SHALL essere puri, tranne `typecheck`, le funzioni dei moduli nativi `time`, `file` e `socket`,
i costruttori `file.File()` e `socket.Socket()` e i metodi di `File` e `Socket`. I metodi che modificano un contenitore
(`Append`, `Insert`, `Remove`, `Clear`) SHALL restare puri: la modifica degli oggetti non è
controllata in questa versione.

#### Scenario: tempo
- **WHEN** un `assert` chiama `time.Milliseconds()`
- **THEN** a runtime è l'errore `Milliseconds is not pure`
