## ADDED Requirements

### Requirement: Un registro dei server per ogni esecuzione dei test

`runtest` SHALL eseguire i test completi con `CPL2_IPC_DIR` in una sua cartella temporanea, cosi' che non vedano i server dell'utente ne' quelli di un'altra esecuzione.

#### Scenario: due esecuzioni insieme
- **WHEN** due `runtest` girano nello stesso momento e un test registra il server `conto`
- **THEN** la `Register` riesce in tutti e due
