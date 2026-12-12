## MODIFIED Requirements

### Requirement: Variabili della comprehension

Nella forma senza tipo `v` e `k` SHALL seguire le regole dello statement `for each`: devono essere
dichiarate nel contesto corrente (una variabile visibile solo da un livello superiore, o non
dichiarata, è un errore a runtime che nomina la variabile), la comprehension non le dichiara e dopo
l'espressione SHALL contenere l'ultimo valore assegnato (invariate con zero elementi). Nella forma
con il tipo (`[e for each int v in x]`) la comprehension dichiara le variabili, visibili solo in `e`
e nella condizione `with` (capability `loop-variable-declaration`).

#### Scenario: Valore dopo la comprehension

- **WHEN** con `var int x:=0` viene eseguito `a:=[x for each x in [1,2,3]]` e poi `? x`
- **THEN** viene stampato `3`

#### Scenario: Variabile non dichiarata

- **WHEN** viene eseguito `? [z for each z in [1]]` senza dichiarare `z`
- **THEN** il programma stampa un errore che contiene `z` e termina con exit diverso da 0

#### Scenario: Variabile dichiarata dalla comprehension

- **WHEN** viene eseguito `? [z * 10 for each int z in [1,2]]` senza dichiarare `z`, e poi `? z`
- **THEN** viene stampato `[10,20]` e poi il programma termina con un errore a runtime che nomina `z`
