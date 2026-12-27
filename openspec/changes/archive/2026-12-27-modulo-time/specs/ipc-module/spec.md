## ADDED Requirements

### Requirement: I timer durante ipc.Serve

Mentre `ipc.Serve` aspetta le chiamate, i timer scaduti SHALL scattare, fra una chiamata e l'altra. Non SHALL contare nel numero di chiamate servite.

#### Scenario: un server con un timer
- **WHEN** un programma con un timer da 100 millisecondi e un server registrato esegue `ipc.Serve(350)` e nessuno chiama
- **THEN** l'osservatore gira 3 volte e il risultato e' `0`
