# loop-variable-declaration Specification

## Purpose
Definisce la variabile dichiarata nella testa di `for`, `for each` e delle comprehension: un tipo
prima del nome dichiara una variabile che vive solo nel ciclo o nell'espressione, come quella di
`catch (T e)`.

## Requirements

### Requirement: Un tipo nella testa dichiara la variabile
Nella testa di `for`, `for each`, array comprehension e dict comprehension (entrambe le forme) un
tipo prima del nome SHALL dichiarare una variabile nuova con quel tipo. Senza tipo il nome SHALL
indicare una variabile esistente, con le regole di oggi, e il p-code dei programmi senza la forma
nuova SHALL restare identico.

#### Scenario: for
- **WHEN** viene eseguito `for int i := 1 to 3` con un corpo che stampa `i`, senza aver dichiarato `i`
- **THEN** vengono stampati `1`, `2`, `3`

#### Scenario: for con downto e step
- **WHEN** viene eseguito `for int i := 10 downto 1 step -4` con un corpo che stampa `i`
- **THEN** vengono stampati `10`, `6`, `2`

#### Scenario: for each con valore e chiave
- **WHEN** viene eseguito `for each str s, int p in ["alfa", "beta"]` con un corpo che stampa `p, ":", s`
- **THEN** vengono stampati `0:alfa` e `1:beta`

#### Scenario: array comprehension
- **WHEN** viene eseguito `? [v * 2 for each int v in [1, 2, 3]]` senza aver dichiarato `v`
- **THEN** viene stampato `[2,4,6]`

#### Scenario: dict comprehension parallela
- **WHEN** viene eseguito `? {y:x for each int x : str y in [1, 2] : ["a", "b"]}`
- **THEN** il dizionario stampato ha le coppie `"a":1` e `"b":2`

#### Scenario: forma senza tipo invariata
- **WHEN** si compila un fixture esistente che usa solo le forme senza tipo
- **THEN** il p-code è identico byte per byte a quello prodotto prima della modifica

### Requirement: Due variabili seguono la stessa regola
Quando la testa ha due variabili (`v, k` di `for each` e delle comprehension, `v : w` della dict
comprehension parallela) SHALL essere entrambe dichiarate, ciascuna con il suo tipo, oppure entrambe
senza tipo. Una testa che ne dichiara una sola SHALL essere un errore di compilazione, contato nel
codice d'uscita: `declare both 'v' and 'k' in the loop head, or neither`.

#### Scenario: solo la prima dichiarata
- **WHEN** si compila `for each int v, k in [1]` con `k` dichiarata prima
- **THEN** il compilatore stampa `<file>:<riga>:<colonna>: declare both 'v' and 'k' in the loop head, or neither` ed esce con codice almeno 1

#### Scenario: solo la seconda dichiarata in una comprehension
- **WHEN** si compila `? [v for each v, int k in [1]]` con `v` dichiarata prima
- **THEN** il compilatore stampa `declare both 'v' and 'k' in the loop head, or neither` ed esce con codice almeno 1

#### Scenario: entrambe dichiarate
- **WHEN** si compila ed esegue `for each int v, int k in [5]` con un corpo che stampa `k, v`
- **THEN** viene stampato `05`

### Requirement: Visibilità della variabile dichiarata nella testa
Una variabile dichiarata nella testa SHALL essere visibile nel corpo del ciclo e nella sua condizione
`with`; in una comprehension nell'espressione (`e`, oppure `ke` e `ve`) e nella condizione `with`.
SHALL NOT essere visibile nella collezione, né dopo l'`end` o la parentesi che chiude la
comprehension.

#### Scenario: dopo il ciclo il nome non esiste
- **WHEN** dopo `for each int v in [1, 2] ... end` il programma esegue `? v` senza altre dichiarazioni di `v`
- **THEN** il programma termina con un errore a runtime che nomina `v`

#### Scenario: un ciclo successivo dichiara lo stesso nome
- **WHEN** il programma esegue `for int i := 1 to 2 ... end` e poi `for each str i in ["a"] ... end` con corpi che stampano `i`
- **THEN** vengono stampati `1`, `2`, `a` senza errori

#### Scenario: la collezione vede il nome esterno
- **WHEN** il modulo dichiara `var array[int] v := [3, 4]` e una func, che non dichiara `v`, restituisce `[v + 1 for each int v in v]`
- **THEN** la collezione è l'array del modulo e la func restituisce `[4,5]`

#### Scenario: la condizione with vede la variabile
- **WHEN** viene eseguito `for each int v in [1, 2, 3] with v <> 2` con un corpo che stampa `v`
- **THEN** vengono stampati `1` e `3`

### Requirement: Conflitti con altri nomi
Una variabile dichiarata nella testa SHALL seguire le regole delle variabili di blocco: un nome già
dichiarato nello stesso corpo (un blocco esterno aperto, la funzione con i suoi parametri, il livello
del modulo fino a quel punto) SHALL essere l'errore di compilazione `name 'x' is already declared
outside this block`. In una funzione un nome del modulo non conta.

#### Scenario: nome già dichiarato
- **WHEN** si compila `var int i := 0` seguito da `for int i := 1 to 3 ... end`
- **THEN** il compilatore stampa `name 'i' is already declared outside this block` ed esce con codice almeno 1

#### Scenario: cicli annidati con nomi diversi
- **WHEN** viene eseguito `for int i := 1 to 2` con dentro `for int j := 1 to 2` che stampa `i, j`
- **THEN** vengono stampati `11`, `12`, `21`, `22`

#### Scenario: ciclo annidato con lo stesso nome
- **WHEN** si compila `for int i := 1 to 2` con dentro `for int i := 1 to 2`
- **THEN** il compilatore stampa `name 'i' is already declared outside this block` ed esce con codice almeno 1

#### Scenario: un nome del modulo in una funzione
- **WHEN** il modulo dichiara `var int i := 9` e una proc esegue `for int i := 1 to 2` stampando `i`, poi il modulo stampa `i`
- **THEN** vengono stampati `1`, `2` e poi `9`

### Requirement: Tipo della variabile a ogni giro
I valori assegnati a ogni giro SHALL seguire le regole di `:=` con il tipo della testa: promozione
int -> float sempre, controllo del tipo con `--typecheck`. Un messaggio che nomina la variabile SHALL
mostrare il nome scritto, senza suffisso.

#### Scenario: promozione
- **WHEN** viene eseguito `for each float f in [1, 2]` con un corpo che stampa `f`
- **THEN** vengono stampati `1.0` e `2.0`

#### Scenario: tipo incompatibile con --typecheck
- **WHEN** con `--typecheck` viene eseguito `for each int v in [1, "a"]`
- **THEN** il programma si interrompe al secondo elemento con un errore di tipo che nomina `v` e non `v.<n>`

#### Scenario: for su una variabile float
- **WHEN** viene eseguito `for float x := 1 to 3`
- **THEN** il programma si interrompe con lo stesso errore a runtime di oggi per un `for` su una variabile `float`
