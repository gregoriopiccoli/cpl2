## ADDED Requirements

### Requirement: Il modulo zip non e' puro

Le funzioni del modulo `zip` e i metodi di `Zip` SHALL non essere puri.

#### Scenario: in una func pura
- **WHEN** una func `pure` chiama `zip.Crc32("a.txt")`
- **THEN** l'errore a runtime e' `Crc32 is not pure`
