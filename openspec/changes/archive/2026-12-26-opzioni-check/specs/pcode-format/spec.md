## ADDED Requirements

### Requirement: Il segno CHECK davanti ai contratti
Il compilatore SHALL emettere `CHECK` prima di ogni pezzo di contratto e di ogni salvataggio di `old`, senza cambiare la versione del p-code. L'interprete SHALL toglierlo al caricamento, con tutto il pezzo quando i contratti non si controllano. `CHECK` SHALL NOT contare nelle impronte delle domande e delle librerie native, e `verify` SHALL ignorarlo.

#### Scenario: nessun costo
- **WHEN** si esegue senza opzioni una func con un `pre` e un `post`
- **THEN** le sue chiamate eseguono gli stessi pcode della func senza contratti

#### Scenario: libreria di prima
- **WHEN** si ricompila solo il `.pcd` di un modulo con func `native auto` che hanno contratti
- **THEN** la libreria costruita prima si usa ancora
