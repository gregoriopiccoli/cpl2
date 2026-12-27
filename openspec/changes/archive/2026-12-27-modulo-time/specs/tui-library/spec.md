## ADDED Requirements

### Requirement: I timer durante tui.Run

Durante `tui.Run` i timer del programma SHALL scattare, e dopo ogni scatto lo schermo SHALL essere ridisegnato. I controlli SHALL NOT ricevere un tasto per questo.

#### Scenario: un osservatore cambia un'etichetta
- **WHEN** l'osservatore di un `time.Timer(1000)` assegna `ora.text` mentre la finestra e' aperta
- **THEN** la finestra mostra il testo nuovo senza che si prema un tasto
