## ADDED Requirements

### Requirement: I messaggi sulle opzioni dell'interprete sono in inglese
Un errore nella riga di comando dell'interprete SHALL essere segnalato su stderr, prima delle
istruzioni d'uso, con uno dei messaggi `unknown option: <opzione>`,
`option <opzione> requires a value`, `option <opzione> does not take a value: <valore>`, gli stessi
del compilatore. Le istruzioni d'uso e gli altri messaggi dell'interprete non cambiano.

#### Scenario: opzione sconosciuta
- **WHEN** l'utente esegue `./interpreter -z fib.pcd`
- **THEN** su stderr compare `unknown option: -z` seguito dalle istruzioni d'uso, e il codice di uscita e' 1

#### Scenario: valore non accettato
- **WHEN** l'utente esegue `./interpreter -c=on fib.pcd`
- **THEN** su stderr compare `option -c does not take a value: on` e il codice di uscita e' 1
