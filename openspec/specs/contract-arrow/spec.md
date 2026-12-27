# contract-arrow Specification

## Purpose

La forma breve dei contratti `A >> B` sulla riga della testata di una func, proc o metodo e di un
blocco `begin`: `A` è un `pre` e `B` un `post`, visibili dove si legge la firma. Serve soprattutto a
dichiarare le transizioni di stato (`proc Close() Opened >> Closed`), ma vale per ogni contratto.

## Requirements

### Requirement: La freccia nella testata di func, proc e metodi

Il compilatore SHALL accettare, alla fine della riga di firma di una func, proc o metodo con corpo
(dopo i parametri, l'eventuale `<I>`, i modificatori `local`/`pure` e `observer`), una **freccia**
in una di tre forme: `A >> B`, `A >>`, `>> B`, con `A` e `B` espressioni. `>>` SHALL essere un token
nuovo, descritto come `'>>'` nei messaggi di errore di sintassi. Un sorgente che non usa `>>`
SHALL dare lo stesso p-code di prima.

#### Scenario: pre e post sulla riga
- **WHEN** si esegue `func int doppio(int n) n >= 0 >> result = n * 2`, `result := n * 2`, `end`, `? doppio(4)`
- **THEN** l'output è `8`

#### Scenario: solo il post
- **WHEN** si compila `proc p(int x) >> x > 0` con un corpo
- **THEN** la compilazione riesce con codice di uscita 0

#### Scenario: solo il pre
- **WHEN** si compila `proc p(int x) x > 0 >>` con un corpo
- **THEN** la compilazione riesce con codice di uscita 0

#### Scenario: dopo i modificatori
- **WHEN** si compila `func int f(int n) pure local n >= 0 >> result >= 0` con un corpo
- **THEN** la compilazione riesce e `f` è pure e local

#### Scenario: prima dei modificatori
- **WHEN** si compila `func int f(int n) n >= 0 >> result >= 0 pure`
- **THEN** è un errore di sintassi

#### Scenario: su una funzione abstract
- **WHEN** si compila in una classe `func int f(int n) n >= 0 >> result >= 0 abstract`
- **THEN** è un errore di sintassi

#### Scenario: fuori da una testata
- **WHEN** si compila `var bool b := 1 >> 2`
- **THEN** è un errore di sintassi

### Requirement: La freccia nella testa di un begin

Il compilatore SHALL accettare la freccia, nelle stesse tre forme, alla fine della riga di un
`begin`, dopo l'eventuale etichetta. Una stringa subito dopo `begin` SHALL essere sempre
l'etichetta: un'espressione `A` che comincia con una stringa SHALL essere scritta tra parentesi.

#### Scenario: begin con freccia
- **WHEN** al livello di modulo `x` vale `1` e si esegue `begin x >= 0 >> x = old.x + 1`, `x := x + 1`, `end`, `? x`
- **THEN** l'output è `2`

#### Scenario: begin con etichetta e freccia
- **WHEN** si compila `begin "passo" x >= 0 >> x > 0` con un corpo e `end`
- **THEN** la compilazione riesce e `"passo"` è l'etichetta del blocco

#### Scenario: condizione che comincia con una stringa
- **WHEN** si compila `begin ("a" = s) >> s = "a"` con un corpo e `end`
- **THEN** la compilazione riesce e la condizione di ingresso è `"a" = s`

### Requirement: A è un pre e B è un post

La parte `A` SHALL comportarsi come un `pre` scritto per primo nella testa del corpo (o del
blocco): valutata all'ingresso, dopo il binding dei parametri e dopo il pre implicito di uno stato,
prima dei `pre` scritti nel corpo. La parte `B` SHALL comportarsi come un `post` scritto per primo:
valutata all'uscita normale, prima dei `post` scritti nel corpo, con `old` e `result` come in un
`post`.

#### Scenario: pre della freccia violato
- **WHEN** `func int r(int n) n >= 0 >> result >= 0` ha corpo `result := n` e il programma chiama `r(-1)`
- **THEN** l'esecuzione fallisce con un errore `pre` sulla riga della firma, senza eseguire il corpo

#### Scenario: post della freccia violato
- **WHEN** `func int r(int n) >> result > n` ha corpo `result := n` e il programma chiama `r(1)`
- **THEN** l'esecuzione fallisce con un errore `post` sulla riga della firma

#### Scenario: ordine con i pre del corpo
- **WHEN** `proc p(int x) x > 0 >>` ha nel corpo `pre x > 10` e il programma chiama `p(-1)`
- **THEN** fallisce il pre della freccia, non quello del corpo

#### Scenario: post di un begin con le var del blocco
- **WHEN** si esegue `begin >> k = 5`, `var int k := 5`, `end`
- **THEN** il blocco termina senza errori: `k` nel post è la var dichiarata nel blocco

### Requirement: Le regole dei contratti valgono per la freccia

`A` e `B` SHALL seguire le regole di `pre` e `post`: `old` fuori da `B` è l'errore di compilazione
`'old' can only be used in a post condition`, le chiamate in `A` e `B` sono in un contesto puro (un
chiamato non puro è `<f> is not pure`), una condizione non `bool` è `pre: the condition is not a
bool` / `post: the condition is not a bool`.

#### Scenario: old nella parte A
- **WHEN** si compila `proc p(int x) old.x > 0 >> x > 0`
- **THEN** il compilatore segnala `'old' can only be used in a post condition`

#### Scenario: chiamata non pura
- **WHEN** `func bool g(int n)` non è pure, `proc p(int x) g(x) >>` ha un corpo e il programma chiama `p(1)`
- **THEN** l'esecuzione fallisce con `g is not pure`

### Requirement: Il messaggio riporta la condizione

Quando la condizione `A` o `B` è `false`, l'errore a runtime SHALL essere `pre: <testo di A>` o
`post: <testo di B>`, con il testo della condizione come è scritto nel sorgente, senza gli spazi
all'inizio e alla fine. Se la condizione occupa più righe il messaggio SHALL essere `pre failed` /
`post failed`.

#### Scenario: messaggio del pre
- **WHEN** `func int r(int n) n >= 0 >> result >= 0` è chiamata con `r(-1)` dentro un `try`
- **THEN** il messaggio dell'errore preso dal `catch` è `pre: n >= 0`

#### Scenario: messaggio del post con iif
- **WHEN** un metodo `func bool Open(bool ok) >> iif(result, Opened, Closed)` restituisce `true` lasciando l'istanza fuori dallo stato `Opened`
- **THEN** l'esecuzione fallisce con `post: iif(result, Opened, Closed)`

#### Scenario: condizione su più righe
- **WHEN** la parte `A` è `(n >= 0 and` seguita su un'altra riga da `n < 10) >>` e il pre è violato
- **THEN** l'esecuzione fallisce con `pre failed`

### Requirement: La freccia in un metodo di uno stato

In un metodo dentro un `with` di una classe la parte `A` SHALL essere un pre in più, valutato dopo il
pre implicito dello stato: lo stato di partenza, il suo messaggio e la regola delle ridefinizioni
SHALL restare quelli del `with`. Ripetere in `A` la condizione dello stato SHALL essere ammesso.

#### Scenario: transizione dichiarata
- **WHEN** in una classe con stati `Opened` e `Closed` il metodo `proc Close() Opened >> Closed` dentro `with ... Opened` porta l'istanza in `Closed`, e il programma chiama `Close()` su un'istanza aperta
- **THEN** la chiamata termina senza errori

#### Scenario: chiamata fuori stato
- **WHEN** lo stesso `Close()` è chiamato su un'istanza chiusa
- **THEN** l'esecuzione fallisce con `Close: the instance is not in state <m>.<C>.Opened`, il messaggio del pre implicito, prima della parte `A`

### Requirement: La freccia non cambia il p-code né la verifica

Una funzione o un `begin` con la freccia SHALL compilare agli stessi pcode della stessa funzione o
`begin` con `A` e `B` scritti come `pre` e `post` (con il testo come messaggio) all'inizio del
corpo; possono cambiare solo le `LINE`, perché le due parti stanno sulla riga della firma. Nessun
pcode nuovo, la versione del p-code SHALL restare invariata, e `verify` SHALL trattare le due parti
come `pre` e `post`.

#### Scenario: verify di una freccia
- **WHEN** si esegue `cpl2-verify --all` su un modulo con `func int Isqrt(int n) n >= 0 >> result >= 0` e una chiamata `Isqrt(-1)`
- **THEN** l'obbligo `pre of Isqrt` della chiamata è `refuted`
