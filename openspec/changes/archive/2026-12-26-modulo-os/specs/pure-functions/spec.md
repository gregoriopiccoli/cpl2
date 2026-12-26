## ADDED Requirements

### Requirement: Il modulo os e i Pipe non sono puri

Le funzioni del modulo `os` e i metodi di `file.Pipe` SHALL non essere puri.

#### Scenario: in una func pura
- **WHEN** una func `pure` chiama `os.Exist("a.txt")`
- **THEN** l'errore a runtime e' `Exist is not pure`
