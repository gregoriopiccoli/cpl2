# threads Specification

## Purpose
Eseguire una func o una proc in un thread con `start`, aspettarla e averne il risultato con `Join`, `Result`, `Finished` e `JoinAny`, con regole certe per gli errori, le attese e la fine del programma. I thread girano insieme, uno per core.

## Requirements

### Requirement: start lancia una chiamata in un thread
`start <chiamata>` SHALL eseguire in un thread una func, una proc o un metodo scritti in cpl2 e tornare senza aspettarne la fine. Il valore SHALL essere un `thread[T]` per una func con risultato `T`, un `thread` per una proc, un `channel[T]` per un generatore di `T`. Classi e built-in SHALL essere un errore, e cosi' un argomento `@x`.

#### Scenario: una func
- **WHEN** `f` e' `func int f(int n)` con `result := n * 2` e si esegue `var thread[int] t := start f(21)` e `? t.Result()`
- **THEN** stampa `42`

#### Scenario: un built-in
- **WHEN** si esegue `start At("a", "casa")`
- **THEN** c'e' un errore a runtime

#### Scenario: un generatore
- **WHEN** `conta(3)` e' un generatore che da' 1, 2, 3 e si esegue `for each int x in start conta(3)`
- **THEN** il ciclo riceve 1, 2, 3 e finisce

### Requirement: Gli argomenti si controllano allo start
Il legame degli argomenti e i `pre` SHALL essere valutati prima che `start` torni, e un loro errore SHALL essere un errore sulla riga dello `start`.

#### Scenario: troppi argomenti
- **WHEN** `proc p()` si lancia alla riga 5 con `start p(1)`
- **THEN** l'errore e' `too many parameters calling p`, alla riga 5

### Requirement: Le variabili che un thread puo' usare
In un thread diverso dal principale una variabile di modulo che non e' ne' costante ne' `shared` SHALL essere un errore a runtime, in lettura e in scrittura: `'n' is not shared: a thread cannot use it`. Costanti, func, classi, enum e tipi SHALL restare utilizzabili.

#### Scenario: lettura
- **WHEN** `var int n := 1` e' del modulo e una proc lanciata con `start` esegue `? n`
- **THEN** l'errore e' `'n' is not shared: a thread cannot use it`

#### Scenario: costante
- **WHEN** la variabile e' `const int N := 1`
- **THEN** il thread la legge

### Requirement: Join, Result e Finished
`t.Join()` SHALL aspettare la fine del thread. `t.Result()`, solo per una func, SHALL aspettarla e dare il valore. `t.Finished()` SHALL dire senza aspettare se il thread ha finito. Se il thread si e' fermato per un errore, `Join` e `Result` SHALL rilanciarlo con la sua posizione di origine.

#### Scenario: un errore
- **WHEN** la proc lanciata esegue `raise("ko")` alla riga 3 del modulo `m` e il principale chiama `t.Join()` dentro un `try`
- **THEN** il `catch` riceve un errore con messaggio `ko` e riga `3`

### Requirement: Join su un array
`Join(tt)` SHALL aspettare tutti i thread dell'array, anche quando qualcuno e' fallito, e poi rilanciare l'errore del primo fallito nell'ordine dell'array.

#### Scenario: uno fallisce
- **WHEN** il primo di tre thread fallisce subito e gli altri durano di piu'
- **THEN** quando `Join(tt)` da' l'errore gli altri due hanno finito

### Requirement: JoinAny da' il primo che finisce
`JoinAny(tt)` SHALL aspettare che almeno un thread dell'array sia finito e dare la posizione di quello finito per primo, senza rilanciare il suo errore. Un array vuoto SHALL essere un errore.

#### Scenario: il piu' veloce
- **WHEN** `tt` contiene un thread che dura 500 ms e uno che ne dura 100
- **THEN** `JoinAny(tt)` da' `1`

#### Scenario: uno alla volta, come finiscono
- **WHEN** si ripete `tt.Remove(JoinAny(tt))` finche' `tt.Len > 0`
- **THEN** i thread si ricevono nell'ordine in cui finiscono

### Requirement: La fine del programma aspetta i thread
Quando il principale finisce senza errori, il programma SHALL aspettare i thread ancora vivi. L'errore di un thread che nessuno ha ricevuto SHALL essere scritto su stderr, con codice d'uscita 1. Se il principale si ferma per un errore, gli altri thread SHALL essere fermati.

#### Scenario: errore non chiesto
- **WHEN** un thread fallisce e nessuno chiama `Join` o `Result`
- **THEN** su stderr compare `<modulo>:<riga>: <messaggio>` e il codice d'uscita e' 1

### Requirement: Thread che si aspettano a vicenda
Quando nessun thread puo' andare avanti e nessuno aspetta qualcosa di esterno al programma, SHALL esserci l'errore `all threads are waiting`.

#### Scenario: una coda che nessuno riempie
- **WHEN** l'unico thread del programma esegue `own coda when coda.Len > 0` con la coda vuota
- **THEN** l'errore e' `all threads are waiting`

### Requirement: Le attese sui canali
Mentre `Send`, `Next`, `Eof` o un `for each` aspettano un canale gli altri thread SHALL andare avanti. Se nessun thread puo' andare avanti SHALL esserci l'errore `all threads are waiting`. Dentro `own` queste operazioni SHALL essere un errore.

#### Scenario: nessuno chiude
- **WHEN** l'unico thread che scrive finisce senza `Close()` e il principale scorre il canale con `for each`
- **THEN** dopo l'ultimo valore il principale ha l'errore `all threads are waiting`

#### Scenario: in own
- **WHEN** si esegue `c.Send(1)` dentro `own n`
- **THEN** l'errore e' `Send: not allowed inside own`

### Requirement: Un generatore che nessuno legge piu'
Un generatore lanciato con `start` SHALL fermarsi al prossimo `yield`, senza errori, quando il suo canale viene chiuso da altri o non e' piu' raggiungibile. Alla fine del programma quelli fermi su un canale pieno SHALL fermarsi allo stesso modo.

#### Scenario: Close di chi legge
- **WHEN** il principale legge due valori da `start conta(1000)` e chiama `Close()`
- **THEN** il programma finisce senza errori

#### Scenario: un generatore infinito
- **WHEN** `for each int x in start naturali() while x < 3` finisce e il programma arriva in fondo
- **THEN** il programma termina con codice 0

### Requirement: I thread girano insieme
I thread SHALL eseguire codice cpl2 nello stesso momento, usando piu' core quando ci sono. Fra le istruzioni di due thread che non si aspettano con `Join`, `Result`, `own` o un canale l'ordine SHALL NOT essere garantito. Quello che un thread ha fatto prima di finire, di lasciare un `own` o di spedire un valore SHALL essere visibile a chi aspetta quel fatto.

#### Scenario: due calcoli
- **WHEN** quattro thread fanno ognuno un calcolo lungo che usa solo variabili locali, su una macchina con almeno quattro core
- **THEN** il programma finisce in molto meno della somma dei quattro tempi

#### Scenario: due pipe
- **WHEN** due thread leggono ognuno la pipe di un programma, e il secondo programma scrive prima
- **THEN** la riga del secondo si legge senza aspettare il primo

### Requirement: Un errore del programma non rompe l'interprete
Qualunque uso di variabili e oggetti da piu' thread SHALL dare un risultato o un errore di cpl2, mai la fine improvvisa dell'interprete.

#### Scenario: un oggetto ceduto
- **WHEN** un thread modifica l'array che ha ricevuto mentre chi l'ha ceduto continua a leggerlo
- **THEN** chi l'ha ceduto ha l'errore `the value was handed over to a thread at ...`

### Requirement: Le stampe di piu' thread
Il testo scritto da un `?` o da un `??` SHALL uscire intero, senza pezzi di altri thread in mezzo.

#### Scenario: due thread che stampano
- **WHEN** due thread eseguono mille volte `? "aaaa", "bbbb"`
- **THEN** ogni riga dell'uscita e' `aaaabbbb`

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
