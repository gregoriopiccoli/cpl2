## ADDED Requirements

### Requirement: ipc esegue codice che verify non vede

`verify` SHALL trattare `ipc.Serve` e ogni chiamata su un `ipc.Proxy` come codice sconosciuto, che puo' cambiare variabili del modulo, attributi e stati. Per `reads` e `modifies` SHALL contare come una chiamata che non si puo' seguire.

#### Scenario: una variabile del modulo
- **WHEN** una func assegna 1 alla variabile di modulo `n`, che un metodo registrato puo' cambiare, chiama `ipc.Serve(0)` e poi ha `assert n = 1`
- **THEN** l'`assert` non e' `proved`

### Requirement: Register e Object possono dare nil

`verify` SHALL considerare `nil` un risultato possibile di `ipc.Register` e `ipc.Object`.

#### Scenario: slot che non accetta nil
- **WHEN** un programma ha `var ipc.Proxy! c := ipc.Object("conto")`
- **THEN** l'obbligo `type of c` e' `not proved`
