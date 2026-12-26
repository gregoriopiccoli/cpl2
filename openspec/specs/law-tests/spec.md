# law-tests Specification

## Purpose
Permette di scrivere nel sorgente di un modulo i test delle leggi e gli esempi di una funzione o di
una classe, e di eseguirli con un'opzione dell'interprete senza cambiare l'esecuzione normale.

## Requirements

### Requirement: L'istruzione test
Il compilatore SHALL accettare a livello di modulo `test <f> for each [<campioni>]` e `test
<f>(<argomenti>) [= <valore>]`, dove `<f>` e' un nome o un nome qualificato di una func, proc o
classe. `test` SHALL essere una parola riservata. I campioni SHALL essere una lista di espressioni
tra parentesi quadre.

#### Scenario: test delle leggi
- **WHEN** si compila `test euclidea for each [point(), point()]` in un modulo che dichiara `euclidea`
- **THEN** la compilazione riesce con codice di uscita 0

#### Scenario: esempio
- **WHEN** si compila `test somma(1, 2) = 3` in un modulo che dichiara `somma`
- **THEN** la compilazione riesce con codice di uscita 0

### Requirement: Senza l'opzione i test sono saltati
Senza l'opzione dei test l'interprete SHALL saltare ogni `test` senza valutarne niente: campioni,
argomenti e valore atteso non sono valutati e il programma si comporta come se l'istruzione non ci
fosse.

#### Scenario: test saltato
- **WHEN** viene eseguito senza opzioni un modulo con `func int f(int a) pure`, `result := a`, `end`, `test f(1) = 2` e `? "fine"`
- **THEN** viene stampato `fine` e il programma termina con codice 0

### Requirement: Le leggi del soggetto di un test
Il test `test <f> for each [...]` SHALL eseguire le leggi del soggetto di `<f>`: le leggi
dell'astratta che `<f>` implementa (`<a>` su una funzione o una classe) se c'e', altrimenti le leggi
di `<f>` stessa. Una legge SHALL essere eseguita con il soggetto legato a `<f>`. Un test su un `<f>`
il cui soggetto non ha leggi SHALL fallire con `test <f>: no laws`.

#### Scenario: leggi dell'astratta
- **WHEN** `distance` ha due leggi, `euclidea` dichiara `<distance>` e il modulo esegue con l'opzione dei test `test euclidea for each [point()]`
- **THEN** girano le due leggi di `distance` con `distance` legato a `euclidea`

#### Scenario: leggi di una funzione concreta
- **WHEN** `somma` e' una func con corpo, `law somma.commutativa(int a, int b) somma(a, b) = somma(b, a)`, e il modulo esegue con l'opzione dei test `test somma for each [1, 2, 3]`
- **THEN** la legge gira su 9 casi e il test passa

### Requirement: I campioni si assegnano per tipo, in tutte le combinazioni
Per ogni legge, ogni parametro SHALL prendere i campioni che appartengono al suo tipo con le regole
di `is`, e la legge SHALL essere eseguita su ogni combinazione, una volta per combinazione. I
campioni SHALL essere rivalutati per ogni caso, cosi' che una legge che modifica un parametro non
cambi i casi successivi. Una legge con un parametro che nessun campione riempie SHALL essere
saltata e segnalata nel riepilogo.

#### Scenario: campioni di tipi diversi
- **WHEN** la legge `law Pila.push_top(Pila p, int v)` gira con `test ListaPila for each [ListaPila(), 0, 7]`
- **THEN** la legge gira su 2 casi: `p` e' un `ListaPila` nuovo ogni volta, `v` e' `0` e poi `7`

#### Scenario: legge senza campioni per un parametro
- **WHEN** una legge ha un parametro `int v` e il test ha solo campioni `point`
- **THEN** la legge e' saltata e il riepilogo dice `law <soggetto>.<nome> skipped: no sample of type int for v`

### Requirement: Fallimento di una legge
Una legge SHALL fallire su un caso quando vale `false`, quando un suo `post` e' falso o quando
solleva un errore. Il fallimento SHALL essere segnalato su stderr con il modulo e la riga del
`test`, il nome della legge, l'implementazione e il valore di ogni parametro: `<modulo>:<riga>: law
<soggetto>.<nome> failed for <f>: <p1> = <v1>, <p2> = <v2>`, seguito dal messaggio dell'errore
quando c'e'. Un fallimento SHALL NOT fermare gli altri casi e gli altri test.

#### Scenario: legge violata
- **WHEN** `law somma.zero(int a) somma(a, 0) = a` gira su `somma` che restituisce `a + b + 1`, con `test somma for each [5]` alla riga 9 del modulo `m`
- **THEN** su stderr compare `m:9: law somma.zero failed for somma: a = 5` e i test successivi girano

### Requirement: Gli esempi
`test <f>(<argomenti>) = <valore>` SHALL chiamare `<f>` con gli argomenti e confrontare il
risultato con il valore usando `=`; risultato diverso o errore SHALL essere un fallimento,
segnalato come `<modulo>:<riga>: test <f> failed: expected <valore>, got <risultato>` o con il
messaggio dell'errore. Senza `= <valore>` il test SHALL passare quando la chiamata non solleva
errori.

#### Scenario: esempio sbagliato
- **WHEN** con l'opzione dei test gira `test somma(1, 2) = 4` alla riga 7 del modulo `m`, e `somma(1, 2)` vale `3`
- **THEN** su stderr compare `m:7: test somma failed: expected 4, got 3`

### Requirement: La modalita' test
Con l'opzione dei test l'interprete SHALL eseguire il programma principale come senza l'opzione, e
ogni `test` del programma principale SHALL girare nel punto in cui e' scritto. I `test` dei moduli
importati SHALL essere saltati.

#### Scenario: test di un modulo importato
- **WHEN** il programma principale importa un modulo che contiene un `test` e viene eseguito con l'opzione dei test
- **THEN** il `test` del modulo importato non gira

### Requirement: Il riepilogo dei test
Se almeno un `test` e' girato, alla fine l'interprete SHALL scrivere su stderr `test: <p> passed,
<f> failed` (con `, <s> skipped` quando una legge e' stata saltata) e SHALL terminare con codice 1
se almeno un test e' fallito, altrimenti con il codice che avrebbe avuto senza l'opzione. Un
programma senza `test` SHALL NOT stampare il riepilogo.

#### Scenario: tutti i test passano
- **WHEN** un modulo con due test che passano viene eseguito con l'opzione dei test
- **THEN** su stderr compare `test: 2 passed, 0 failed` e il codice di uscita e' 0

#### Scenario: nessun test
- **WHEN** un modulo senza `test` viene eseguito con l'opzione dei test
- **THEN** su stderr non compare il riepilogo e il codice di uscita e' quello dell'esecuzione normale

#### Scenario: un test fallito
- **WHEN** un modulo con un test che passa e uno che fallisce viene eseguito con l'opzione dei test
- **THEN** su stderr compare `test: 1 passed, 1 failed` e il codice di uscita e' 1

### Requirement: Una classe generica come soggetto

`test C for each [<campioni>]` SHALL eseguire le leggi di una classe generica `C` del modulo. Dentro la legge `C` SHALL essere la classe generica, che la legge
istanzia con gli argomenti che scrive.

#### Scenario: legge che istanzia la classe
- **WHEN** `law fvector.scrive(int! i, float! x)` costruisce `fvector[3]()`, scrive `a[i] := x` e ha `post a[i] = x`, e si esegue con `--laws` `test fvector for each [0, 2, 1.5]`
- **THEN** la legge e' provata sulle due combinazioni e il test passa

#### Scenario: classe generica senza leggi
- **WHEN** si esegue `test fvector for each [0]` e `fvector` non ha leggi
- **THEN** il messaggio e' `test fvector: no laws` e il test fallisce

### Requirement: Le leggi generiche nei test
`test g for each [...]`, con `g` che dichiara `<f[A]>` ed `f` generica, SHALL provare le leggi di `f` con `T` uguale ad `A`: i campioni si assegnano secondo i tipi cosi' ottenuti. Una legge di `f` senza parametri di tipo SHALL valere per ogni istanziazione.

#### Scenario: campioni del tipo giusto
- **WHEN** `rev` dichiara `<compare[int]>`, la legge e' `law [T] compare.opposti(T a, T b) ...` e si esegue `test rev for each [1, 2]`
- **THEN** la legge gira su 4 casi

#### Scenario: nessun campione
- **WHEN** si esegue `test rev for each ["a"]`
- **THEN** la legge e' saltata con `no sample of type int for a`
