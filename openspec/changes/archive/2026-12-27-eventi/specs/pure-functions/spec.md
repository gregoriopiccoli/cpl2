## ADDED Requirements

### Requirement: Un evento non e' puro

Emettere un evento in un contesto puro SHALL essere l'errore delle altre funzioni non pure.

#### Scenario: in una func pura
- **WHEN** una func `pure` chiama l'evento `cambiato`
- **THEN** l'errore a runtime e' `cambiato is not pure`
