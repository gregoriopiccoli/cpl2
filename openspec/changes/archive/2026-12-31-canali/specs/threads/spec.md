## ADDED Requirements

### Requirement: Le attese sui canali
Mentre `Send`, `Next`, `Eof` o un `for each` aspettano un canale gli altri thread SHALL andare avanti. Se nessun thread puo' andare avanti SHALL esserci l'errore `all threads are waiting`. Dentro `own` queste operazioni SHALL essere un errore.

#### Scenario: nessuno chiude
- **WHEN** l'unico thread che scrive finisce senza `Close()` e il principale scorre il canale con `for each`
- **THEN** dopo l'ultimo valore il principale ha l'errore `all threads are waiting`

#### Scenario: in own
- **WHEN** si esegue `c.Send(1)` dentro `own n`
- **THEN** l'errore e' `Send: not allowed inside own`
