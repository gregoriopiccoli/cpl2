## ADDED Requirements

### Requirement: verify segue lo stato di un Socket

`verify` SHALL conoscere lo stato di un `socket.Socket` creato nella funzione e dare un obbligo `pre of Socket.<metodo>` per ogni metodo che richiede uno stato. Il codice sconosciuto SHALL farlo dimenticare.

#### Scenario: Accept su un socket chiuso
- **WHEN** una proc crea un socket e chiama subito `Accept()`
- **THEN** `pre of Socket.Accept` e' `refuted`

### Requirement: Lo stato dopo Bind, Listen e Connect

`verify` SHALL legare lo stato del socket al risultato di `Bind`, `Listen` e `Connect`: lo stato cambia solo se il risultato e' `true`.

#### Scenario: risultato controllato
- **WHEN** il corpo e' `if s.Bind(0)`, poi `s.Listen()` nel ramo
- **THEN** `pre of Socket.Listen` e' `proved`

#### Scenario: risultato ignorato
- **WHEN** dopo `s.Bind(0)` il programma chiama `s.Listen()` senza guardare il risultato
- **THEN** `pre of Socket.Listen` non e' `proved`
