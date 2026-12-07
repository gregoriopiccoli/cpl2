# Spec Delta

## MODIFIED Requirements

### Requirement: I messaggi sulle opzioni di runtest sono in inglese
Un errore nella riga di comando di `runtest` SHALL essere segnalato su stderr con uno dei messaggi
`unknown option: <opzione>`, `option <opzione> requires a value`,
`option <opzione> does not take a value: <value>`, gli stessi degli altri programmi del progetto.

#### Scenario: opzione sconosciuta
- **WHEN** l'utente esegue `./runtest -z`
- **THEN** su stderr compare `unknown option: -z` e il codice di uscita non e' 0

### Requirement: I casi di errore a runtime sono test eseguiti
Ogni caso che deve fallire a runtime con un'istruzione che un `try` può contenere SHALL stare nel test
completo della sua funzionalità (`x.cpl` con `x.out`), in un `try` che dopo l'istruzione stampa
`NON FALLITO` e con un `catch (error err)` che stampa `err.Line()` e `err.Message()`, così `runtest`
ne controlla messaggio e riga.

#### Scenario: un caso convertito
- **WHEN** `test/int_div.cpl` contiene il caso `? 1 / 0` in un `try` con la sentinella e il `catch` descritto
- **THEN** `runtest` passa se `test/int_div.out` contiene `<riga>: integer division by zero` e fallisce se l'errore non scatta più (compare `NON FALLITO`)
