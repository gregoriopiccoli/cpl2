## ADDED Requirements

### Requirement: Il tipo del risultato si verifica alla fine della func

Con `--typecheck`, alla fine del corpo di una func il valore di `result` SHALL appartenere al tipo dichiarato, qualunque esso sia; altrimenti SHALL esserci un errore di tipo sulla riga dell'`end`.
Senza `--typecheck` non SHALL esserci nessun controllo.

#### Scenario: oggetto chiuso dopo result
- **WHEN** `func File.Opened! apri()` esegue `result := f` e poi `f.Close()`, con `--typecheck`
- **THEN** la chiamata da' un errore su `result`

#### Scenario: tipo with su un oggetto
- **WHEN** `positivo` e' `C! with this.n > 0` e una func con quel risultato esegue `result := c` e poi `c.n := -5`, con `--typecheck`
- **THEN** la chiamata da' un errore su `result`

#### Scenario: valore ancora nel tipo
- **WHEN** l'oggetto cambia dopo `result := c` ma resta nel tipo dichiarato
- **THEN** la func ritorna senza errori

### Requirement: Il controllo all'assegnazione di result resta

Un valore che non sta nel tipo SHALL continuare a dare l'errore sulla riga di `result := ...`.

#### Scenario: valore sbagliato
- **WHEN** una func `int` esegue `result := "a"`, con `--typecheck`
- **THEN** l'errore e' sulla riga dell'assegnazione
