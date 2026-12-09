## ADDED Requirements

### Requirement: inherited è una chiamata opaca
`verify` SHALL trattare `LOAD_INHERITED` come un valore sconosciuto con gli effetti di una chiamata
(variabili del modulo arbitrarie, percorso approssimato), senza fermare l'unità con `unsupported`.

#### Scenario: metodo con inherited
- **WHEN** si verifica una classe il cui metodo `f()` ritorna `inherited() + 1`
- **THEN** l'unità del metodo non riporta `unsupported LOAD_INHERITED`
