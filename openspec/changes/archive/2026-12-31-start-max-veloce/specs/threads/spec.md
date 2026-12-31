## MODIFIED Requirements

### Requirement: start max limita i thread
`start max <n> <chiamata>` SHALL lanciare un thread se quelli occupati del programma, tranne il principale, sono meno di `n`; altrimenti SHALL eseguire la chiamata subito, nel thread corrente. `n` SHALL essere un intero letterale o un nome. I thread occupati lanciati con `start max n` SHALL NOT portare il totale oltre `n`. Un thread che aspetta un lavoro SHALL NOT contare come occupato.

#### Scenario: una ricorsione
- **WHEN** `fibt(n)` esegue `start max 8 fibt(n-1)` e poi `fibt(n-2)` nel corpo, e si chiama `fibt(20)`
- **THEN** il risultato e' quello di `fib(20)` e non ci sono mai piu' di 8 thread occupati oltre al principale

#### Scenario: nessun thread
- **WHEN** si esegue `var thread[int] t := start max 0 f(3)`
- **THEN** `f` e' gia' stata eseguita, `t.Finished()` e' `true` e `t.Result()` da' il suo valore

## ADDED Requirements

### Requirement: Un posto usato per un lavoro minuscolo
Dopo un lavoro di `start max` durato meno di 0,1 millisecondi il suo posto SHALL poter restare chiuso per qualche millisecondo: intanto uno `start max` SHALL poter eseguire la chiamata sul posto anche se i thread occupati sono meno di `n`. Il risultato del programma SHALL NOT dipenderne.

#### Scenario: una ricorsione senza soglia
- **WHEN** `f(n)` esegue `start max 8 f(n-1)` a ogni livello e si chiama `f(25)`
- **THEN** il risultato e' quello di `f` senza `start`, e il tempo resta dello stesso ordine

### Requirement: La testa di una chiamata sul posto
Un errore nel legare gli argomenti o in un `pre` di una func lanciata con `start max` SHALL uscire dallo `start`, e uno del corpo da `Result` o `Join`, qualunque strada l'interprete scelga per eseguirla.

#### Scenario: un pre falso
- **WHEN** `f` ha `pre n > 0` e si esegue `start max 0 f(0)` con i contratti accesi
- **THEN** l'errore `pre failed` esce dalla riga dello `start`

#### Scenario: un errore dopo i pre
- **WHEN** `f` ha `pre n > 0`, il corpo esegue `raise("ko")` e si scrive `t := start max 0 f(1)`, poi `t.Result()`
- **THEN** l'errore `ko` esce da `Result`
