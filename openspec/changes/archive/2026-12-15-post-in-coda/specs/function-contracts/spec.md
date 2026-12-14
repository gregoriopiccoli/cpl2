# Spec Delta

## RENAMED Requirements

- FROM: `### Requirement: pre e post solo in testa al corpo`
- TO: `### Requirement: pre in testa, post in testa o in coda`

## MODIFIED Requirements

### Requirement: pre in testa, post in testa o in coda
Il compilatore SHALL accettare `pre <cond> [: <msg>]` e `post <cond> [: <msg>]` come prime
istruzioni del corpo di una func, proc o metodo, o di un blocco `begin`, in qualsiasi ordine tra loro e
separati eventualmente da righe vuote o di commento. Il compilatore SHALL accettare `post` anche
come ultime istruzioni dello stesso corpo, direttamente prima del suo `end`, separate eventualmente
da righe vuote o di commento; testa e coda possono esserci insieme. I `post` in coda SHALL
comportarsi come quelli in testa: si controllano all'uscita nell'ordine del testo e vedono gli
stessi nomi, le variabili del corpo comprese.

#### Scenario: testa del corpo
- **WHEN** si compila `proc p(int i)` con corpo `pre i>=0`, `post i>=0`, `? i`
- **THEN** la compilazione riesce con codice di uscita 0

#### Scenario: testa di un begin
- **WHEN** si compila un modulo con `begin`, `pre x>0`, `post x>0`, `? x`, `end`
- **THEN** la compilazione riesce con codice di uscita 0

#### Scenario: coda del corpo
- **WHEN** `func int doppio(int n)` ha corpo `result := 2 * n`, `post result = 2 * n`, e il programma esegue `? doppio(3)`
- **THEN** stampa `6`

#### Scenario: testa e coda insieme, nell'ordine del testo
- **WHEN** `func int f(int n)` ha corpo `post result > 0 : "testa"`, `result := n`, `post result > 10 : "coda"`, e il programma chiama `f(0)` e poi `f(5)`
- **THEN** la prima chiamata fallisce con `post: testa` e la seconda con `post: coda`, ciascuna sulla riga del suo `post`

#### Scenario: un post in coda vede le variabili del corpo
- **WHEN** `func int f(int n)` ha corpo `var int t := n + 1`, `result := t`, `post t = n + 1`, e il programma chiama `f(4)`
- **THEN** la chiamata restituisce `5` senza errori

#### Scenario: coda di un begin
- **WHEN** viene eseguito `begin`, `var int q := 1`, `q := q - 1`, `post q > 0 : "q non positivo"`, `end`
- **THEN** l'esecuzione fallisce con `post: q non positivo` sulla riga del `post`

### Requirement: pre e post fuori posto
Un `pre` dopo un'altra istruzione, o fuori da un corpo e da un `begin`, SHALL essere un errore di
compilazione posizionato e contato nel codice di uscita: `'pre' must be at the start of a func,
proc, method or begin block`. Un `post` che non è né in testa né in coda (seguito da un'altra
istruzione dello stesso corpo, dentro un blocco che non è il corpo, come un `if` o un ciclo, o
fuori da un corpo e da un `begin`) SHALL essere l'errore di compilazione, contato, `'post' must be
at the start or at the end of a func, proc, method or begin block`, sul primo `post` della coda.

#### Scenario: pre a metà corpo
- **WHEN** si compila `proc p(int i)` con corpo `? i` seguito da `pre i>=0`
- **THEN** il compilatore segnala `'pre' must be at the start of a func, proc, method or begin block` sulla riga del `pre` ed esce con codice diverso da 0

#### Scenario: pre in coda
- **WHEN** si compila `func int f(int n)` con corpo `result := n` seguito da `pre n > 0`
- **THEN** il compilatore segnala `'pre' must be at the start of a func, proc, method or begin block` sulla riga del `pre`

#### Scenario: post a metà corpo
- **WHEN** si compila `proc g()` con corpo `? 1`, `post true`, `? 2`
- **THEN** il compilatore segnala `'post' must be at the start or at the end of a func, proc, method or begin block` alla posizione del `post` ed esce con codice diverso da 0

#### Scenario: post dentro un if
- **WHEN** si compila `proc h(bool b)` con corpo `if b`, `post b`, `end`
- **THEN** il compilatore segnala `'post' must be at the start or at the end of a func, proc, method or begin block` alla posizione del `post`

#### Scenario: post a livello di modulo
- **WHEN** si compila un modulo che contiene `post x>0` fuori da ogni corpo e da ogni `begin`
- **THEN** il compilatore segnala `'post' must be at the start or at the end of a func, proc, method or begin block`

#### Scenario: pre a metà di un begin
- **WHEN** si compila un `begin` con `? x` seguito da `pre x>0`
- **THEN** il compilatore segnala `'pre' must be at the start of a func, proc, method or begin block` sulla riga del `pre`
