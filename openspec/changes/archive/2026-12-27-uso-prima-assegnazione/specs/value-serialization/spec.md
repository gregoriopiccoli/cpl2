## ADDED Requirements

### Requirement: Attributi senza valore dopo Retrieve

Con `--typecheck`/`-c`, un'istanza letta da `Retrieve` con un attributo che esclude `nil` e non ha un valore, ne' nel file ne' dall'inizializzatore, SHALL dare un errore che nomina la classe e l'attributo.

#### Scenario: attributo aggiunto dopo il salvataggio
- **WHEN** il file e' stato scritto prima che la classe avesse `var int! b`, senza valore iniziale
- **THEN** `Retrieve` si ferma con un messaggio che contiene `attribute b has no value`
