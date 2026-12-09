## MODIFIED Requirements

### Requirement: Variabili delle dict comprehension

Nella forma senza tipo le due variabili, in entrambe le forme, SHALL seguire le regole dello statement
`for each`: devono essere dichiarate nel contesto corrente (altrimenti errore a runtime che nomina la
variabile), la comprehension non le dichiara e dopo l'espressione SHALL contenere l'ultimo valore
assegnato (invariate con zero elementi). Con `--typecheck` l'assegnazione segue le regole di `STORE`.
Nella forma con il tipo (`{ke:ve for each int v, str k in x}`, `{ke:ve for each int v : str w in A :
B}`) la comprehension dichiara le due variabili, visibili solo in `ke`, `ve` e nella condizione
`with` (capability `loop-variable-declaration`).

#### Scenario: Valore dopo la comprehension

- **WHEN** con `var int x:=0` viene eseguito `d:={k:x for each x,k in [1,2,3]}` e poi `? x`
- **THEN** viene stampato `3`

#### Scenario: Variabile non dichiarata

- **WHEN** viene eseguito `? {z:1 for each y:z in [1] : [2]}` con `y` dichiarata e `z` no
- **THEN** il programma stampa un errore che contiene `z` e termina con exit diverso da 0

#### Scenario: Variabili dichiarate dalla comprehension

- **WHEN** viene eseguito `? {k:v for each int v, int k in [7]}` senza dichiarare `v` e `k`
- **THEN** viene stampato un dizionario con la sola coppia `"0":7`, e `v` e `k` non esistono dopo
  l'espressione
