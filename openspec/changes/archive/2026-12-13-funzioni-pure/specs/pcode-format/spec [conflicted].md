## MODIFIED Requirements

### Requirement: L'operando di CALL è il numero degli argomenti seguito dai flag

L'operando del pcode `CALL` SHALL essere un intero non negativo `n`, il numero di elementi sulla
pila dopo il chiamato (valori e marcatori dei nomi), seguito facoltativamente da uno spazio e da
lettere di flag, in qualunque ordine, ciascuna al più una volta: `N` (parametri per nome o
referenze `@v`), `S` (spread `x!`), `V` (chiamata verificata: prevista dal formato, mai emessa dal
compilatore, eseguita come la stessa chiamata senza `V`), `P` (chiamata in un contesto puro: il
chiamato deve essere puro, capability `pure-functions`). L'aggiunta di `P` non cambia la versione
del p-code: un `.pcd` 0.0.2 scritto prima non contiene `P` e si esegue come prima.

#### Scenario: flag V
- **WHEN** un `.pcd` contiene `CALL 1 V` al posto di `CALL 1` per la chiamata `f(3)`
- **THEN** il programma si carica ed esegue `f(3)` con gli stessi controlli e lo stesso risultato di `CALL 1`

#### Scenario: flag P
- **WHEN** si compila `assert f(3) = 1` e `assert p(1, b:=2)`
- **THEN** il p-code contiene `CALL 1 P` e `CALL 3 NP`

#### Scenario: un p-code compilato prima
- **WHEN** si esegue senza ricompilare un `.pcd` 0.0.2 compilato prima del cambio con un `assert` che chiama una funzione non pura
- **THEN** il programma si esegue come prima, senza il controllo di purezza
