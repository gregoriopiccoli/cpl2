## ADDED Requirements

### Requirement: I corpi tradotti girano insieme
I corpi `native auto` SHALL girare insieme a quelli degli altri thread, con gli stessi risultati dei corpi cpl2. Un calcolo lungo in un corpo tradotto SHALL NOT bloccare gli altri thread fino alla sua fine.

#### Scenario: un calcolo lungo
- **WHEN** un thread esegue un ciclo tradotto che dura due secondi e un altro crea molti oggetti
- **THEN** il secondo va avanti durante i due secondi
