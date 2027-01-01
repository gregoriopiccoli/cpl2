## ADDED Requirements

### Requirement: Register con i thread

Per una chiamata di `ipc.Register` con `multithread` o `threads` `verify` SHALL dare l'obbligo `pre of ipc.Register`: `threads` almeno 1 e non insieme a `multithread := false`, e l'oggetto `const` quando le chiamate vanno nei thread. SHALL essere `refuted` solo se la chiamata fallisce certamente.

#### Scenario: una costante del modulo
- **WHEN** si verifica `ipc.Register("conto", c, threads := 4)` con `const Conto! c := Conto()`
- **THEN** l'obbligo e' `proved`

#### Scenario: un oggetto appena costruito
- **WHEN** si verifica `ipc.Register("conto", Conto(), multithread := true)`
- **THEN** l'obbligo e' `refuted`

#### Scenario: un oggetto ricevuto
- **WHEN** l'oggetto e' un parametro della func
- **THEN** l'obbligo e' `not proved`
