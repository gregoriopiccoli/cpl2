## ADDED Requirements

### Requirement: verify elenca le domande

`verify` SHALL stampare `<modulo>:<riga>: question "<frase>" <stato>` per ogni `=?` del modulo, con stato `open` senza esito, `outdated` se
l'impronta scritta non e' quella calcolata, altrimenti l'esito. Quelle `ok` SHALL comparire solo con `--all`.

#### Scenario: domanda aperta
- **WHEN** una func ha alla riga 2 `=? "il doppio di n"`
- **THEN** `verify` stampa `m:2: question "il doppio di n" open`

#### Scenario: codice cambiato dopo l'esito
- **WHEN** l'esito e' `ok` e il corpo e' cambiato
- **THEN** `verify` stampa la domanda con `outdated`

### Requirement: Le domande non sono obblighi

Con almeno una domanda `verify` SHALL stampare, prima del riepilogo, `verify: questions: <n> open, <n> outdated, <n> ko, <n> ask, <n> ok`. Le
domande SHALL non cambiare i conti del riepilogo ne' il codice d'uscita.

#### Scenario: domanda ko
- **WHEN** l'unico problema di un modulo e' una domanda `ko`
- **THEN** `verify` la stampa, dice `0 refuted` ed esce con 0
