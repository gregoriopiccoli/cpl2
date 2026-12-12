## MODIFIED Requirements

### Requirement: Variabili del for each locali

Nella forma senza tipo la variabile del valore e, se presente, quella della chiave SHALL essere già
dichiarate nel contesto corrente (il modulo per il codice di livello esterno, la funzione o procedura
per il suo corpo). Un nome non dichiarato nel contesto corrente, anche se visibile da un livello
superiore, SHALL interrompere il programma con un errore che lo nomina, prima della prima iterazione.
Nella forma con il tipo (`for each int v, int k in ...`) le variabili sono dichiarate dal `for each`
stesso (capability `loop-variable-declaration`).

#### Scenario: Variabili dichiarate nel modulo

- **WHEN** a livello esterno vengono dichiarate `var int i,k` e poi eseguito
  `for each i,k in [5,6]`
- **THEN** il ciclo viene eseguito normalmente

#### Scenario: Variabile del valore non dichiarata

- **WHEN** viene eseguito `for each j in [1,2]` senza che `j` sia mai stato dichiarato
- **THEN** il corpo non viene eseguito e il programma si interrompe con un messaggio che contiene
  `j`

#### Scenario: Chiave visibile solo dal livello superiore

- **WHEN** il modulo dichiara `var int k` e una procedura che dichiara solo `var int v` esegue
  `for each v,k in [1]`
- **THEN** il corpo non viene eseguito e il programma si interrompe con un messaggio che contiene
  `k`

#### Scenario: Variabili dichiarate dal for each

- **WHEN** viene eseguito `for each int j, int k in [1,2]` senza che `j` e `k` siano mai stati
  dichiarati
- **THEN** il ciclo viene eseguito normalmente

### Requirement: Valore delle variabili dopo il ciclo

Nella forma senza tipo, al termine del ciclo le variabili SHALL contenere l'ultimo valore e l'ultima
chiave assegnati, anche se il filtro `with` ha saltato il corpo per quell'elemento; se la collezione
è vuota SHALL conservare il valore che avevano prima del `for each`. Nella forma con il tipo le
variabili non esistono dopo il ciclo.

#### Scenario: Dopo un ciclo completo

- **WHEN** dopo `for each i,k in [7,8] ... end` vengono stampati `i` e `k`
- **THEN** vengono stampati `8` e `1`

#### Scenario: Dopo un ciclo vuoto

- **WHEN** con `i:=4` dopo `for each i in [] ... end` viene stampato `i`
- **THEN** viene stampato `4`

#### Scenario: Dopo un for each con il tipo

- **WHEN** dopo `for each int i in [7,8] ... end`, senza altre dichiarazioni di `i`, viene stampato
  `i`
- **THEN** il programma termina con un errore a runtime che nomina `i`
