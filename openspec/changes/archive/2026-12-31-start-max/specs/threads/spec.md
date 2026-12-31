## ADDED Requirements

### Requirement: start max limita i thread
`start max <n> <chiamata>` SHALL lanciare un thread se quelli vivi del programma, tranne il principale, sono meno di `n`; altrimenti SHALL eseguire la chiamata subito, nel thread corrente. `n` SHALL essere un intero letterale o un nome. I thread creati con `start max n` SHALL NOT portare quelli vivi oltre `n`.

#### Scenario: una ricorsione
- **WHEN** `fibt(n)` esegue `start max 8 fibt(n-1)` e poi `fibt(n-2)` nel corpo, e si chiama `fibt(20)`
- **THEN** il risultato e' quello di `fib(20)` e non ci sono mai piu' di 8 thread oltre al principale

#### Scenario: nessun thread
- **WHEN** si esegue `var thread[int] t := start max 0 f(3)`
- **THEN** `f` e' gia' stata eseguita, `t.Finished()` e' `true` e `t.Result()` da' il suo valore

### Requirement: start max ha le regole di start
Argomenti ceduti, variabili utilizzabili ed errori SHALL essere gli stessi, che la chiamata giri in un thread o sul posto. Un errore del corpo SHALL uscire da `Result` o `Join`, non dalla riga dello `start`.

#### Scenario: un array ceduto
- **WHEN** si esegue `start max 0 p(a)`, con `a` un array, e poi `a.Len`
- **THEN** l'errore e' `the value was handed over to a thread at ...`

#### Scenario: una variabile di modulo
- **WHEN** `var int n := 1` e' del modulo e `f`, che legge `n`, si lancia con `start max 0 f()`
- **THEN** `Join` da' l'errore `'n' is not shared: a thread cannot use it`

#### Scenario: un errore del corpo
- **WHEN** `f` esegue `raise("ko")` e si scrive `t := start max 0 f()`, poi `? "dopo"`, poi `t.Join()`
- **THEN** stampa `dopo` e l'errore `ko` esce da `Join`

### Requirement: Dove start max non si puo' usare
`start max` su un generatore SHALL essere l'errore `start: max cannot be used with a generator`, e mentre il thread corrente ha un `own` aperto `start: max cannot be used inside own`, anche quando ci sono posti liberi.

#### Scenario: un generatore
- **WHEN** `conta` e' un generatore e si esegue `start max 8 conta(3)`
- **THEN** c'e' il primo errore

#### Scenario: dentro own
- **WHEN** nel corpo di `own n` si esegue `start max 8 f()`
- **THEN** c'e' il secondo errore

### Requirement: max non e' una parola riservata
`max` SHALL avere questo significato solo subito dopo `start` e quando sulla stessa riga segue un numero o un nome.

#### Scenario: una func di nome max
- **WHEN** `func int! max(int x)` e' del modulo e si esegue `(start max(3)).Result()`
- **THEN** si lancia quella func
