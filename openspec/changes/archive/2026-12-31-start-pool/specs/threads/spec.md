## ADDED Requirements

### Requirement: start pool mette in coda
`start pool <n> <chiamata>` SHALL dare subito un `thread[T]` e SHALL NOT eseguire il corpo nel thread che lancia. Il lavoro SHALL partire quando e' il primo della coda, unica per il programma, e i lavori del pool in esecuzione sono meno di `n`. Il principale e i thread lanciati senza `pool` non contano.

#### Scenario: piu' lavori che posti
- **WHEN** si lanciano 8 volte `start pool 3 dorme()`, dove `dorme` esegue `time.Sleep(300)`, e poi `? "lanciati"`
- **THEN** `lanciati` esce subito e non ci sono mai piu' di 3 thread oltre al principale

#### Scenario: l'ordine
- **WHEN** si esegue `start pool 1 dice(i)` per `i` da 1 a 5, e `dice` stampa `i`
- **THEN** l'uscita e' `1 2 3 4 5`

### Requirement: Chi aspetta lascia il posto
Un lavoro del pool fermo in `Join`, `Result`, `JoinAny`, su un canale o all'ingresso di un `own` SHALL NOT occupare un posto; uno che calcola o aspetta una pipe, un socket, un programma o `time.Sleep` SHALL occuparlo. Chi si sveglia SHALL proseguire senza rimettersi in coda.

#### Scenario: un posto solo e due lavori che si parlano
- **WHEN** `var channel[int]! c := channel[int](1)`, si esegue `start pool 1 legge(c)`, che stampa `c.Next()`, e poi `start pool 1 scrive(c)`, che esegue `c.Send(7)`
- **THEN** l'uscita e' `7`, senza `all threads are waiting`

### Requirement: Il risultato di un lavoro in coda
`Result` e `Join` su un lavoro ancora in coda SHALL toglierlo dalla coda ed eseguirlo nel thread che lo chiede. `Finished` SHALL dare `false` e `JoinAny` SHALL aspettare, senza eseguirlo.

#### Scenario: chiesto prima del suo turno
- **WHEN** `start pool 1 dorme()` tiene il posto per 300 millisecondi, `t := start pool 1 f(3)` e si chiama `t.Result()`
- **THEN** il risultato arriva senza aspettare la fine di `dorme`

#### Scenario: una ricorsione
- **WHEN** `fibp(n)` esegue `a := start pool 4 fibp(n-1)`, poi `fibp(n-2)`, poi `a.Result()`, e si chiama `fibp(18)`
- **THEN** il risultato e' quello di `fib(18)`

### Requirement: start pool ha le regole di start
Gli argomenti SHALL essere ceduti alla riga dello `start`, anche se il lavoro resta in coda. Gli errori degli argomenti, dei default e dei `pre` SHALL uscire dallo `start`; quelli del corpo da `Result` o `Join`.

#### Scenario: un array ceduto a un lavoro in coda
- **WHEN** il posto e' occupato, si esegue `start pool 1 p(a)`, con `a` un array, e poi `a.Len`
- **THEN** l'errore e' `the value was handed over to a thread at ...`

#### Scenario: un pre falso
- **WHEN** `f` ha `pre n > 0`, il posto e' occupato e si esegue `start pool 1 f(0)`
- **THEN** `pre failed` esce dalla riga dello `start`

#### Scenario: un errore del corpo
- **WHEN** `f` esegue `raise("ko")`, si scrive `t := start pool 1 f()` e poi `t.Join()`
- **THEN** l'errore `ko` esce da `Join`

### Requirement: Dove start pool non si puo' usare
`start pool` su un generatore SHALL essere l'errore `start: pool cannot be used with a generator`; con un numero minore di 1 SHALL essere `start: pool: the number of places must be at least 1`.

#### Scenario: un generatore
- **WHEN** `conta` e' un generatore e si esegue `start pool 4 conta(3)`
- **THEN** c'e' il primo errore

#### Scenario: nessun posto
- **WHEN** si esegue `start pool 0 f()`
- **THEN** c'e' il secondo errore

### Requirement: La fine del programma e la coda
Un programma che arriva alla fine SHALL eseguire anche i lavori in coda. Se il principale si ferma per un errore, i lavori in coda SHALL NOT partire.

#### Scenario: nessuno chiede il risultato
- **WHEN** l'ultima riga del programma lancia 5 volte `start pool 2 dice("x")`
- **THEN** escono 5 righe `x`

#### Scenario: il principale si ferma
- **WHEN** ci sono lavori in coda e il principale esegue `raise("basta")` senza che nessuno lo prenda
- **THEN** il programma finisce con codice 1 e quei lavori non sono stati eseguiti

### Requirement: pool non e' una parola riservata
`pool` SHALL avere questo significato solo subito dopo `start` e quando sulla stessa riga segue un numero o un nome.

#### Scenario: una func di nome pool
- **WHEN** `func int! pool(int x)` e' del modulo e si esegue `(start pool(3)).Result()`
- **THEN** si lancia quella func
