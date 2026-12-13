## ADDED Requirements

### Requirement: Le chiamate nei pre e nei post sono pure

Ogni chiamata scritta nella condizione o nel messaggio di un `pre` o di un `post` (di una funzione
o di un blocco `begin`) SHALL controllare a runtime, prima di eseguire il chiamato, che sia puro
(capability `pure-functions`); altrimenti SHALL essere l'errore a runtime `<nome> is not pure`
alla riga del contratto. Vale anche quando la funzione che contiene il contratto non è pura.

#### Scenario: pre con una funzione pura
- **WHEN** si esegue `func bool positivo(int n) pure`, `result := n > 0`, `end`, `proc p(int x)`, `pre positivo(x)`, `end`, `p(3)`
- **THEN** l'esecuzione termina con codice 0

#### Scenario: post con una funzione non pura
- **WHEN** un `post conta() > 0` chiama `conta`, func senza `pure`
- **THEN** all'uscita dalla funzione è l'errore a runtime `conta is not pure` alla riga del `post`
