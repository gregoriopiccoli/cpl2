## ADDED Requirements

### Requirement: Descrizione del modulo param
Le funzioni di `param` SHALL essere descritte in `nativi/param.cpl`, con le regole degli altri moduli interni.

#### Scenario: prova delle descrizioni
- **WHEN** si esegue `nativi_test.sh`
- **THEN** ogni firma di `param` e' descritta e uguale a quella dell'interprete
