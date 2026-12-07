# Spec Delta

## MODIFIED Requirements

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

#### Scenario: errore nel default di un parametro
- **WHEN** alla riga 4 è dichiarata `proc p(int a := 1 div 0)` e alla riga 9 il programma chiama `p()`
- **THEN** il messaggio riporta la riga 4, quella del default, e non la riga della chiamata

## ADDED Requirements

### Requirement: Una condizione non booleana
Una condizione di `if`, `elseif`, `while`, `until` o del `with` di un `for each` o di una comprensione
che non vale `true` o `false` SHALL essere l'errore `la condizione non e' un bool: <valore>`, con il
valore stampato, qualunque sia il costrutto.

#### Scenario: while con un intero
- **WHEN** il programma esegue `while 1`
- **THEN** l'errore è `la condizione non e' un bool: 1`

#### Scenario: with di un for each con nil
- **WHEN** il programma esegue `for each v in [nil] with v`
- **THEN** l'errore è `la condizione non e' un bool: nil`
