## ADDED Requirements

### Requirement: Il messaggio di opzione sconosciuta di asm e' in inglese
Un'opzione sconosciuta passata ad `asm` SHALL essere segnalata su stderr come
`unknown option: <opzione>`, lo stesso messaggio degli altri programmi del progetto.

#### Scenario: opzione sconosciuta
- **WHEN** l'utente esegue `./asm -b fib.pcd`
- **THEN** su stderr compare `unknown option: -b` e il codice di uscita e' 1
