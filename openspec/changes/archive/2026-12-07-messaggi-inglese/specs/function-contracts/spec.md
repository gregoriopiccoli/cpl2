# Spec Delta

## MODIFIED Requirements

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
