# runtime-errors Specification

## Purpose

Definisce come l'interprete riporta un errore a runtime: con il modulo e la riga del sorgente
dell'istruzione che ha fallito, in una sola riga su stderr, terminando con codice di uscita 1.

## Requirements

### Requirement: Un errore a runtime riporta modulo e riga
Quando l'esecuzione di un programma fallisce, l'interprete SHALL stampare su stderr una sola
riga `<modulo>:<riga>: <messaggio>`, dove `<modulo>` è il nome del modulo il cui p-code
conteneva l'istruzione che ha fallito, `<riga>` è la riga del sorgente di quell'istruzione e
`<messaggio>` è il testo dell'errore. Se la riga non è nota SHALL stampare `<modulo>: <messaggio>`.

#### Scenario: errore nel programma principale
- **WHEN** alla riga 3 di `prova.cpl` il programma esegue `? y` e `y` non esiste
- **THEN** su stderr compare `prova:3: y name not found`

#### Scenario: errore dentro una funzione
- **WHEN** la riga 5 di `prova.cpl`, nel corpo di `func int f()`, fallisce e la chiamata `f()` è alla riga 9
- **THEN** il messaggio riporta `prova:5:`, la riga dell'istruzione nella funzione, non quella della chiamata

#### Scenario: errore in un modulo importato
- **WHEN** `prova` importa `modq` e una funzione di `modq` chiamata da `prova` fallisce alla riga 4 di `modq.cpl`
- **THEN** il messaggio comincia con `modq:4:`

#### Scenario: errore nel binding dei parametri
- **WHEN** alla riga 7 il programma chiama `p(1,2,3)` e `p` ha due parametri
- **THEN** il messaggio riporta la riga 7, quella della chiamata

#### Scenario: errore dopo il ritorno da una chiamata
- **WHEN** alla riga 8 il programma esegue `? f() + nil` e l'errore nasce dopo che `f` è tornata
- **THEN** il messaggio riporta la riga 8, non l'ultima riga eseguita dentro `f`

#### Scenario: condizione di un if o di un while
- **WHEN** alla riga 2 il programma esegue `if 1` (o `while 1`, o `for each v in a with v`) e il corpo comincia alla riga 3
- **THEN** il messaggio riporta la riga 2

#### Scenario: errore al caricamento del p-code
- **WHEN** `bad.pcd`, scritto a mano, contiene `DATE_CONST 20261301`
- **THEN** su stderr compare `bad: invalid date: #20261301`, senza riga, e il programma non parte

#### Scenario: errore nel default di un parametro
- **WHEN** alla riga 4 è dichiarata `proc p(int a := 1 div 0)` e alla riga 9 il programma chiama `p()`
- **THEN** il messaggio riporta la riga 4, quella del default, e non la riga della chiamata

### Requirement: Un errore a runtime termina con codice 1 e lascia lo stdout al programma
Dopo un errore a runtime l'interprete SHALL terminare con codice di uscita 1, anche con
`--bench`. Il messaggio d'errore SHALL NOT comparire sullo standard output, che SHALL contenere
solo quanto il programma ha stampato prima dell'errore.

#### Scenario: codice di uscita
- **WHEN** un programma fallisce a runtime
- **THEN** il codice di uscita dell'interprete è 1, non 134

#### Scenario: stdout pulito
- **WHEN** un programma stampa `1` e poi fallisce con un controllo di tipo di `--typecheck`
- **THEN** lo stdout contiene solo `1` e il messaggio del controllo di tipo compare solo su stderr, una volta

#### Scenario: pcode non implementato
- **WHEN** il programma `ni` esegue alla riga 2 un pcode non implementato (`invariant 1 = 1`, che compila nel pcode `COMMENT`)
- **THEN** su stderr compare `ni:2: pcode not implemented: # da fare invariant ... (pcode 77)`, con modulo, riga, il nome del pcode e il suo operando, e lo stdout contiene solo quanto stampato prima

### Requirement: Riportare la posizione non rallenta l'esecuzione senza errori
Un programma che non fallisce SHALL NOT eseguire nel codice dell'interprete istruzioni in più
per poter riportare la posizione di un errore. Sono esclusi i costi fissi di avvio del linker
dinamico (risoluzione dei simboli della libreria, una volta per esecuzione), che non dipendono
dal programma.

#### Scenario: nessuna istruzione in più
- **WHEN** si misura con callgrind l'interprete su `fib(22)` e su un programma di chiamate di metodi, prima e dopo la modifica, con lo stesso p-code
- **THEN** le istruzioni delle funzioni dell'interprete non superano quelle di prima e il totale cresce al più del costo fisso del linker dinamico, uguale per i due programmi

### Requirement: Una condizione non booleana
Una condizione di `if`, `elseif`, `while`, `until` o del `with` di un `for each` o di una comprensione
che non vale `true` o `false` SHALL essere l'errore `the condition is not a bool: <value>`, con il
valore stampato, qualunque sia il costrutto.

#### Scenario: while con un intero
- **WHEN** il programma esegue `while 1`
- **THEN** l'errore è `the condition is not a bool: 1`

#### Scenario: with di un for each con nil
- **WHEN** il programma esegue `for each v in [nil] with v`
- **THEN** l'errore è `the condition is not a bool: nil`
