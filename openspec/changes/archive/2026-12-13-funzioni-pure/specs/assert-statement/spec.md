## ADDED Requirements

### Requirement: Le chiamate in un assert sono pure

Ogni chiamata scritta nella condizione o nel messaggio di un `assert` SHALL controllare a runtime,
prima di eseguire il chiamato, che sia puro (capability `pure-functions`); altrimenti SHALL essere
l'errore a runtime `<nome> is not pure` alla riga dell'`assert`, con o senza `--typecheck`.

#### Scenario: assert con una funzione pura
- **WHEN** si esegue `func int doppio(int n) pure`, `result := 2 * n`, `end`, `assert doppio(3) = 6`
- **THEN** l'esecuzione termina con codice 0

#### Scenario: assert con una funzione non pura
- **WHEN** si esegue il modulo `m` con `func int f()`, `result := 1`, `end` e alla riga 4 `assert f() = 1`
- **THEN** l'esecuzione termina con codice 1 e su stderr `m:4: f is not pure`
