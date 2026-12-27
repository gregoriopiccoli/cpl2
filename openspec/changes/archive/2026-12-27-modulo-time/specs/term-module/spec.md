## ADDED Requirements

### Requirement: Un timer durante l'attesa di un tasto

Mentre `term.Key` aspetta, i timer scaduti SHALL scattare. Dopo uno scatto `term.Key` SHALL dare `"timer"`, perche' il programma possa ridisegnare. Senza timer accesi SHALL NOT dare mai `"timer"`.

#### Scenario: un orologio senza tasti
- **WHEN** un programma con un timer da un secondo ridisegna a ogni `term.Key()` e nessuno preme tasti
- **THEN** lo schermo si aggiorna ogni secondo

#### Scenario: tempo scaduto
- **WHEN** con un timer da un secondo il programma chiama `term.Key(100)`
- **THEN** dopo circa 100 millisecondi il risultato e' `nil`
