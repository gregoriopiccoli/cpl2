## ADDED Requirements

### Requirement: own in un corpo tradotto
Una func, proc o metodo `native auto` che contiene `own`, anche con `when`, SHALL essere tradotto in C++. Le variabili SHALL essere prese e lasciate come nel corpo cpl2, anche quando il corpo o la condizione finiscono con un errore, e il messaggio e la riga SHALL essere gli stessi.

#### Scenario: un contatore
- **WHEN** quattro thread eseguono una proc `native auto` che fa mille volte `own n`, `n := n + 1`, `end`, con la libreria compilata
- **THEN** alla fine `n` vale 4000

#### Scenario: un errore nel corpo
- **WHEN** il corpo di `own n` in una proc `native auto` esegue `raise("ko")` dentro un `try`, e il `catch` esegue un altro `own n`
- **THEN** il secondo `own` prende la variabile

#### Scenario: aspettare
- **WHEN** una proc `native auto` lanciata con `start` esegue `own coda when coda.Len > 0` con la coda vuota, e poi il principale ci aggiunge un elemento
- **THEN** il thread esegue il corpo dopo l'aggiunta
