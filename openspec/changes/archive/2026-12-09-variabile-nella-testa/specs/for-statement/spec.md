## MODIFIED Requirements

### Requirement: Variabile di ciclo locale

Nella forma senza tipo (`for i := ...`) la variabile di ciclo SHALL essere già dichiarata nel
contesto corrente (il modulo per il codice di livello esterno, la funzione o procedura per il codice
nel suo corpo). Se il nome non è dichiarato nel contesto corrente, anche se esiste in un livello
superiore, il programma SHALL interrompersi con un errore che nomina la variabile, prima di eseguire
il corpo. Nella forma con il tipo (`for int i := ...`) la variabile è dichiarata dal `for` stesso
(capability `loop-variable-declaration`).

#### Scenario: Variabile dichiarata nel modulo

- **WHEN** a livello esterno viene dichiarato `var int i` e poi eseguito `for i:=1 to 3`
- **THEN** il ciclo viene eseguito normalmente

#### Scenario: Variabile dichiarata nella procedura

- **WHEN** una procedura dichiara `var int k` e nel suo corpo esegue `for k:=1 to 3`
- **THEN** il ciclo viene eseguito normalmente

#### Scenario: Variabile non dichiarata

- **WHEN** viene eseguito `for j:=1 to 3` senza che `j` sia mai stato dichiarato
- **THEN** il corpo non viene eseguito e il programma si interrompe con un messaggio che contiene
  `j`

#### Scenario: Variabile visibile solo dal livello superiore

- **WHEN** il modulo dichiara `var int i` e una procedura dello stesso modulo, che non dichiara
  `i`, esegue `for i:=1 to 3`
- **THEN** il corpo non viene eseguito e il programma si interrompe con un messaggio che contiene
  `i`

#### Scenario: Variabile dichiarata dal for

- **WHEN** viene eseguito `for int j:=1 to 3` senza che `j` sia mai stato dichiarato
- **THEN** il ciclo viene eseguito normalmente

### Requirement: Valore della variabile dopo il ciclo

Nella forma senza tipo, al termine normale del ciclo la variabile SHALL contenere il primo valore
oltre la fine (l'ultimo valore del corpo più il passo); se il corpo non è mai stato eseguito SHALL
contenere l'inizio. Nella forma con il tipo la variabile non esiste dopo il ciclo.

#### Scenario: Dopo un to completo

- **WHEN** dopo `for i:=1 to 10 ... end` viene stampato `i`
- **THEN** viene stampato `11`

#### Scenario: Dopo un ciclo vuoto

- **WHEN** dopo `for i:=5 to 1 ... end` viene stampato `i`
- **THEN** viene stampato `5`

#### Scenario: Dopo un for con il tipo

- **WHEN** dopo `for int i:=1 to 10 ... end`, senza altre dichiarazioni di `i`, viene stampato `i`
- **THEN** il programma termina con un errore a runtime che nomina `i`
