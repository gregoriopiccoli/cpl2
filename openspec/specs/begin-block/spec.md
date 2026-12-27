# begin-block Specification

## Purpose
Definisce il blocco `begin ["etichetta"] ... end`: una sezione di istruzioni con un contratto proprio
(`pre` all'ingresso, `post` all'uscita, `old` del blocco) e uno scope di blocco, usabile ovunque si
scrive un'istruzione.

## Requirements

### Requirement: L'istruzione begin
`begin`, seguito facoltativamente da una costante stringa (l'etichetta) e da un a capo, SHALL aprire un
blocco di istruzioni chiuso da `end`, ammesso ovunque è ammessa un'istruzione: livello del modulo,
corpi di func, proc e metodi, dentro altri blocchi (anche altri `begin`). Le istruzioni del blocco
SHALL essere eseguite in ordine come se il blocco non ci fosse.

#### Scenario: begin senza etichetta
- **WHEN** viene eseguito `begin`, `? 1`, `? 2`, `end`, `? 3`
- **THEN** vengono stampati `1`, `2`, `3`

#### Scenario: begin con etichetta, annidato in una proc
- **WHEN** una proc contiene `begin "esterno"` con dentro `begin "interno"`, `? "x"`, `end`, `end`, e il programma la chiama
- **THEN** viene stampato `x`

#### Scenario: begin non è un nome
- **WHEN** si compila `var int begin := 1`
- **THEN** il compilatore segnala un errore di sintassi ed esce con codice diverso da 0

### Requirement: L'etichetta non cambia l'esecuzione
L'etichetta SHALL essere riportata nel p-code (operando di `BEGIN`) e SHALL NOT cambiare l'esecuzione
né i messaggi a runtime.

#### Scenario: etichetta nel p-code
- **WHEN** si compila `begin "ordina"`, `? 1`, `end` e si legge il p-code con `./cpl2-asm`
- **THEN** il listato contiene `BEGIN ordina` e, dopo le istruzioni del blocco, `ENDBEGIN`

### Requirement: Il pre del blocco si controlla all'ingresso
`pre <cond> [: <msg>]` in testa al blocco SHALL essere valutato a ogni esecuzione del blocco, prima
della prima istruzione, nell'ordine in cui è scritto, con i messaggi dei `pre` delle funzioni: `pre
failed`, `pre: <msg>`, `pre: the condition is not a bool`, sulla riga del `pre`.

#### Scenario: pre soddisfatto
- **WHEN** con `var int n := 2` viene eseguito `begin`, `pre n > 0`, `? n`, `end`
- **THEN** viene stampato `2`

#### Scenario: pre violato
- **WHEN** con `var int n := 0` viene eseguito `begin`, `pre n > 0 : "n deve essere positivo"`, `? n`, `end`
- **THEN** l'esecuzione fallisce con `pre: n deve essere positivo` sulla riga del `pre`, senza stampare `n`

### Requirement: Il post del blocco si controlla all'uscita
`post <cond> [: <msg>]` in testa o in coda al blocco SHALL essere valutato a ogni uscita normale dal
blocco, dopo l'ultima istruzione, nell'ordine in cui è scritto, e vede le variabili del blocco con i
valori finali. Messaggi: `post failed`, `post: <msg>`, `post: the condition is not a bool`, sulla
riga del `post`. Un'uscita per errore SHALL NOT valutare i `post`.

#### Scenario: post soddisfatto
- **WHEN** viene eseguito `var int t := 0`, `begin`, `post t = 6`, `t := 1 + 2 + 3`, `end`, `? t`
- **THEN** viene stampato `6`

#### Scenario: post violato
- **WHEN** viene eseguito `var int t := 0`, `begin`, `post t > 0 : "vuoto"`, `t := 0`, `end`
- **THEN** l'esecuzione fallisce con `post: vuoto` sulla riga del `post`

#### Scenario: post e variabili del blocco
- **WHEN** viene eseguito `begin`, `post k = 5`, `var int k := 5`, `end`
- **THEN** il programma termina senza errori

#### Scenario: post in coda
- **WHEN** viene eseguito `begin "blocco"`, `var int k := 5`, `k := k + 1`, `post k = 6`, `end`
- **THEN** il programma termina senza errori

#### Scenario: uscita per errore
- **WHEN** dentro un `try` viene eseguito un `begin` con `post false` e un corpo che esegue `raise("x")`
- **THEN** il `catch` riceve l'errore `x` e non quello del `post`

### Requirement: old nel post del blocco
In un `post` del blocco `old.x` SHALL valere quello che la lettura di `x` dava all'ingresso del blocco,
prima dei suoi `pre`, a ogni esecuzione del blocco (anche nei giri di un ciclo). Come per le funzioni è
il valore, non una copia del contenuto. Un `post` di una funzione SHALL continuare a riferirsi
all'ingresso della funzione.

#### Scenario: old in un ciclo
- **WHEN** con `var int c := 0` viene eseguito tre volte (in un ciclo) `begin`, `post c = old.c + 1`, `c := c + 1`, `end`, e poi `? c`
- **THEN** viene stampato `3` senza errori

#### Scenario: old sbagliato
- **WHEN** con `var int c := 0` viene eseguito `begin`, `post c = old.c + 2`, `c := c + 1`, `end`
- **THEN** l'esecuzione fallisce con `post failed`

#### Scenario: old della funzione e del blocco
- **WHEN** `proc p(int@ x)` ha `post x = old.x + 2` e corpo `x := x + 1`, `begin`, `post x = old.x + 1`, `x := x + 1`, `end`, e il programma chiama `p(@n)` con `n` uguale a 0
- **THEN** la chiamata termina senza errori e `n` vale 2

### Requirement: Il blocco è uno scope
Le variabili dichiarate nel blocco SHALL seguire le regole delle variabili di blocco: esistono fino
all'`end`, un nome già dichiarato fuori nello stesso corpo è un errore di compilazione.

#### Scenario: fuori dal blocco
- **WHEN** viene eseguito `begin`, `var int z := 1`, `end` e poi `? z`
- **THEN** l'esecuzione fallisce con `z name not found`

### Requirement: Un begin senza contratti
Un `begin` senza `pre`, `post` e `old` SHALL eseguire le sue istruzioni come se il blocco non ci fosse,
a parte i pcode `BEGIN`/`ENDBEGIN`, che non hanno effetti. Il p-code dei programmi senza `begin` SHALL
restare identico.

#### Scenario: programmi esistenti
- **WHEN** si compilano i fixture esistenti
- **THEN** il p-code è identico byte per byte a quello prodotto prima della modifica
