# function-contracts Specification

## Purpose
Il contratto di una func, proc o metodo: `pre` controllato all'ingresso e `post` controllato
all'uscita, scritti in testa al corpo (il `post` anche in coda), con `old` e `result` nel `post`.

## Requirements

### Requirement: pre in testa, post in testa o in coda
Il compilatore SHALL accettare `pre <cond> [: <msg>]` e `post <cond> [: <msg>]` come prime
istruzioni del corpo di una func, proc o metodo, o di un blocco `begin`, in qualsiasi ordine tra loro e
separati eventualmente da righe vuote o di commento. Il compilatore SHALL accettare `post` anche
come ultime istruzioni dello stesso corpo, direttamente prima del suo `end`, separate eventualmente
da righe vuote o di commento; testa e coda possono esserci insieme.

#### Scenario: testa del corpo
- **WHEN** si compila `proc p(int i)` con corpo `pre i>=0`, `post i>=0`, `? i`
- **THEN** la compilazione riesce con codice di uscita 0

#### Scenario: testa di un begin
- **WHEN** si compila un modulo con `begin`, `pre x>0`, `post x>0`, `? x`, `end`
- **THEN** la compilazione riesce con codice di uscita 0

#### Scenario: coda del corpo
- **WHEN** `func int doppio(int n)` ha corpo `result := 2 * n`, `post result = 2 * n`, e il programma esegue `? doppio(3)`
- **THEN** stampa `6`

#### Scenario: coda di un begin
- **WHEN** viene eseguito `begin`, `var int q := 1`, `q := q - 1`, `post q > 0 : "q non positivo"`, `end`
- **THEN** l'esecuzione fallisce con `post: q non positivo` sulla riga del `post`

### Requirement: I post in coda valgono come quelli in testa
I `post` in coda SHALL comportarsi come quelli in testa: si controllano all'uscita nell'ordine del
testo e vedono gli stessi nomi, le variabili del corpo comprese.

#### Scenario: testa e coda insieme, nell'ordine del testo
- **WHEN** `func int f(int n)` ha corpo `post result > 0 : "testa"`, `result := n`, `post result > 10 : "coda"`, e il programma chiama `f(0)` e poi `f(5)`
- **THEN** la prima chiamata fallisce con `post: testa` e la seconda con `post: coda`, ciascuna sulla riga del suo `post`

#### Scenario: un post in coda vede le variabili del corpo
- **WHEN** `func int f(int n)` ha corpo `var int t := n + 1`, `result := t`, `post t = n + 1`, e il programma chiama `f(4)`
- **THEN** la chiamata restituisce `5` senza errori

### Requirement: pre e post fuori posto
Un `pre` dopo un'altra istruzione, o fuori da un corpo e da un `begin`, SHALL essere un errore di
compilazione posizionato e contato nel codice di uscita: `'pre' must be at the start of a func,
proc, method or begin block`.

#### Scenario: pre a metà corpo
- **WHEN** si compila `proc p(int i)` con corpo `? i` seguito da `pre i>=0`
- **THEN** il compilatore segnala `'pre' must be at the start of a func, proc, method or begin block` sulla riga del `pre` ed esce con codice diverso da 0

#### Scenario: pre in coda
- **WHEN** si compila `func int f(int n)` con corpo `result := n` seguito da `pre n > 0`
- **THEN** il compilatore segnala `'pre' must be at the start of a func, proc, method or begin block` sulla riga del `pre`

#### Scenario: pre a metà di un begin
- **WHEN** si compila un `begin` con `? x` seguito da `pre x>0`
- **THEN** il compilatore segnala `'pre' must be at the start of a func, proc, method or begin block` sulla riga del `pre`

### Requirement: post fuori dalla testa e dalla coda
Un `post` che non è né in testa né in coda (seguito da un'altra istruzione dello stesso corpo, dentro
un blocco che non è il corpo, come un `if` o un ciclo, o fuori da un corpo e da un `begin`) SHALL
essere l'errore di compilazione, contato, `'post' must be at the start or at the end of a func, proc,
method or begin block`, sul primo `post` della coda.

#### Scenario: post a metà corpo
- **WHEN** si compila `proc g()` con corpo `? 1`, `post true`, `? 2`
- **THEN** il compilatore segnala `'post' must be at the start or at the end of a func, proc, method or begin block` alla posizione del `post` ed esce con codice diverso da 0

#### Scenario: post dentro un if
- **WHEN** si compila `proc h(bool b)` con corpo `if b`, `post b`, `end`
- **THEN** il compilatore segnala `'post' must be at the start or at the end of a func, proc, method or begin block` alla posizione del `post`

#### Scenario: post a livello di modulo
- **WHEN** si compila un modulo che contiene `post x>0` fuori da ogni corpo e da ogni `begin`
- **THEN** il compilatore segnala `'post' must be at the start or at the end of a func, proc, method or begin block`

### Requirement: Il pre si controlla all'ingresso
Ogni `pre` SHALL essere valutato a ogni chiamata, dopo il binding dei parametri e prima della prima
istruzione del corpo, nell'ordine in cui è scritto. Se la condizione è `false` la chiamata SHALL
fallire con un errore a runtime sulla riga del `pre`: `pre failed`, oppure `pre: <msg>` con il
messaggio stampato. Una condizione che non è un `bool` SHALL essere `pre: the condition is not a bool`.

#### Scenario: pre soddisfatta
- **WHEN** `proc p(int i)` ha `pre i>=0` e stampa `i`, e il programma chiama `p(3)`
- **THEN** stampa `3`

#### Scenario: pre violata
- **WHEN** il programma chiama `p(-1)` con lo stesso `p`
- **THEN** l'esecuzione fallisce con `pre failed` sulla riga del `pre`, senza stampare nulla

#### Scenario: pre con messaggio
- **WHEN** `proc q(int i)` ha `pre i>=0 : "i negativo"` e il programma chiama `q(-2)`
- **THEN** l'esecuzione fallisce con `pre: i negativo`

### Requirement: Il post si controlla all'uscita
Ogni `post` SHALL essere valutato a ogni uscita normale dal corpo, dopo l'ultima istruzione,
nell'ordine in cui è scritto, nello stesso contesto del corpo (parametri e variabili locali con i
valori finali). Se la condizione è `false` la chiamata SHALL fallire con un errore a runtime sulla
riga del `post`: `post failed`, oppure `post: <msg>`. Una condizione che non è un `bool` SHALL
essere `post: the condition is not a bool`. Un'uscita per errore a runtime non valuta i `post`.

#### Scenario: post soddisfatta
- **WHEN** `func int quadrato(int x)` ha `post result>=0` e corpo `result := x*x`, e il programma esegue `? quadrato(-3)`
- **THEN** stampa `9`

#### Scenario: post violata
- **WHEN** `func int sbagliata(int x)` ha `post result>x : "troppo piccolo"` e corpo `result := x`, e il programma chiama `sbagliata(1)`
- **THEN** l'esecuzione fallisce con `post: troppo piccolo` sulla riga del `post`

#### Scenario: post vede le variabili locali
- **WHEN** `proc p()` ha `post k=2` e corpo `var int k := 1`, `k := k + 1`, e il programma chiama `p()`
- **THEN** la chiamata termina senza errori

### Requirement: old nel post
Nel `post`, `old.<nome>` SHALL valere quello che la lettura di `<nome>` dava all'ingresso nella
chiamata, prima dei `pre` e del corpo: un parametro, una variabile del modulo, un campo dell'istanza
in un metodo, il valore di un parametro per referenza. È il valore, non una copia del contenuto: un
contenitore modificato sul posto si vede modificato anche in `old`. `old` fuori da un `post` SHALL
essere un errore di compilazione (`'old' can only be used in a post condition`).

#### Scenario: variabile del modulo
- **WHEN** il modulo ha `var int contatore := 0` e `proc incr()` ha `post contatore=old.contatore+1` e corpo `contatore := contatore + 1`, e il programma chiama `incr()` due volte e stampa `contatore`
- **THEN** stampa `2`

#### Scenario: parametro per referenza
- **WHEN** `proc raddoppia(int@ x)` ha `post x=old.x*2` e corpo `x := x*2`, ed è chiamata su una variabile che vale `5`
- **THEN** la variabile vale `10` e la chiamata non fallisce

#### Scenario: post violata con old
- **WHEN** `proc rotta(int@ x)` ha `post x>old.x` e corpo `x := x-1`
- **THEN** la chiamata fallisce con `post failed`

#### Scenario: old fuori dal post
- **WHEN** si compila `var int a := old.b`
- **THEN** il compilatore segnala `'old' can only be used in a post condition`

### Requirement: Nessun costo senza contratti
Le chiamate di func, proc e metodi senza `pre`/`post` SHALL produrre lo stesso p-code di prima e
SHALL NOT eseguire istruzioni in più nell'interprete.

#### Scenario: nessuna istruzione in più
- **WHEN** si misura con callgrind il numero di istruzioni eseguite dall'interprete su `fib(22)` e su un programma di sole chiamate di metodi, prima e dopo la modifica, con lo stesso p-code
- **THEN** il conteggio per chiamata non cresce

### Requirement: require ed ensure non sono parole riservate
`require` ed `ensure` SHALL essere nomi normali: si possono dichiarare e usare come qualsiasi nome.

#### Scenario: nome require
- **WHEN** il programma esegue `var int require := 1` e `? require`
- **THEN** stampa `1`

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
