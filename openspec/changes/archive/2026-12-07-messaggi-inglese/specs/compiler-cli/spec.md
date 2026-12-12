# Spec Delta

## MODIFIED Requirements

### Requirement: I messaggi sulle opzioni sono in inglese
Un errore nella riga di comando del compilatore SHALL essere segnalato con uno dei messaggi
`unknown option: <opzione>`, `option <opzione> requires a value`,
`option <opzione> does not take a value: <value>`, gli stessi degli altri programmi del progetto.

#### Scenario: opzione sconosciuta
- **WHEN** l'utente esegue `compiler -x fib.cpl`
- **THEN** su stderr compare `unknown option: -x` e il codice di uscita e' 1
