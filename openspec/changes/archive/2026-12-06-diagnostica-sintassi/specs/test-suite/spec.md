## ADDED Requirements

### Requirement: I messaggi sulle opzioni di runtest sono in inglese
Un errore nella riga di comando di `runtest` SHALL essere segnalato su stderr con uno dei messaggi
`unknown option: <opzione>`, `option <opzione> requires a value`,
`option <opzione> does not take a value: <valore>`, gli stessi degli altri programmi del progetto.

#### Scenario: opzione sconosciuta
- **WHEN** l'utente esegue `./runtest -z`
- **THEN** su stderr compare `unknown option: -z` e il codice di uscita non e' 0
