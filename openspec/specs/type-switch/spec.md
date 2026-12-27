# type-switch Specification

## Purpose
Definisce `switch type <expr>`: la scelta di un ramo secondo il tipo del valore, con `case` che
elencano tipi (con le regole di `is`) o `nil`, per lavorare con variabili di tipo unione.

## Requirements

### Requirement: Il ramo del primo tipo che contiene il valore
`switch type <expr>` SHALL valutare il selettore una volta ed eseguire le istruzioni del primo `case`,
nell'ordine del sorgente, che elenca un tipo a cui il valore appartiene, poi proseguire dopo l'`end`
senza eseguire altri rami. Un `case` SHALL poter elencare più tipi separati da virgole.

#### Scenario: unione int|str
- **WHEN** per `v` uguale a `5` e poi a `"a"` viene eseguito `switch type v`, `case int`, `? "int"`, `case str`, `? "str"`, `end`
- **THEN** vengono stampati `int` e poi `str`

#### Scenario: primo che corrisponde
- **WHEN** con `v` uguale a `5` viene eseguito `switch type v` con `case any`, `? "any"` prima di `case int`, `? "int"`
- **THEN** viene stampato solo `any`

#### Scenario: più tipi in un case
- **WHEN** con `v` uguale a `1.5` viene eseguito `switch type v`, `case int, float`, `? "numero"`, `else`, `? "altro"`, `end`
- **THEN** viene stampato `numero`

#### Scenario: selettore valutato una volta
- **WHEN** il selettore è la chiamata di una func che stampa `x` e ritorna `"s"`, con tre `case` di cui solo l'ultimo è `str`
- **THEN** `x` viene stampato una sola volta

### Requirement: else e nessuna corrispondenza
Quando nessun `case` corrisponde, `switch type` SHALL eseguire il ramo `else` se c'è; se manca SHALL
non eseguire alcun ramo e proseguire dopo l'`end`, senza errori.

#### Scenario: else
- **WHEN** con `v` uguale a `true` viene eseguito `switch type v`, `case int`, `? 1`, `else`, `? 2`, `end`
- **THEN** viene stampato `2`

#### Scenario: senza else
- **WHEN** con `v` uguale a `true` viene eseguito `switch type v`, `case int`, `? 1`, `end`, `? 3`
- **THEN** viene stampato solo `3`

### Requirement: Appartenenza con le regole di is
Un valore SHALL appartenere al tipo di un `case` esattamente quando `(valore is tipo)` vale `true`:
`nil` solo ad `any` (e a un tipo `with`, che segue il suo tipo base, con base `any` e predicato vero), contenitori aperti controllati elemento per elemento, contenitori marcati per il
loro tipo, istanze anche delle classi derivate e conformi, valori di un'enum alla sua enum, predicato
dei tipi `with` sempre eseguito (anche senza `--typecheck`).

#### Scenario: nil non è un int
- **WHEN** con `var int|str v` (che vale `nil`) viene eseguito `switch type v`, `case int`, `? "int"`, `else`, `? "altro"`, `end`
- **THEN** viene stampato `altro`

#### Scenario: classe derivata
- **WHEN** `class B(A)` e il selettore è `B()`, con `case A`, `? "A"`
- **THEN** viene stampato `A`

#### Scenario: tipo con predicato
- **WHEN** con `type int with this > 0 positivo` e `v` uguale a `-1` e poi a `2` viene eseguito `switch type v`, `case positivo`, `? "pos"`, `case int`, `? "int"`, `end`
- **THEN** vengono stampati `int` e poi `pos`

#### Scenario: array aperto
- **WHEN** con selettore `[1, 2]` viene eseguito `switch type`, `case array[str]`, `? "s"`, `case array[int]`, `? "i"`, `end`
- **THEN** viene stampato `i`

### Requirement: case nil
`case nil` SHALL corrispondere al solo valore `nil`, e può comparire nella lista di un `case` insieme a
dei tipi.

#### Scenario: nil
- **WHEN** con `var int|str v` (che vale `nil`) viene eseguito `switch type v`, `case int, nil`, `? "int o nil"`, `end`
- **THEN** viene stampato `int o nil`

### Requirement: Un case che non è un tipo
Se l'espressione di un `case`, quando viene provata, non è un tipo, `switch type` SHALL fallire con
l'errore a runtime `switch type: <valore> is not a type` sulla riga del `case`. I `case` non provati
(perché un `case` precedente ha già corrisposto) non si valutano. Una classe o func generica scritta
senza argomenti di tipo SHALL fallire invece con `<genere> <modulo>.<nome> is generic: give its type
arguments`.

#### Scenario: un nome che vale un intero
- **WHEN** con `var int t := 3` e `v` uguale a `"a"` viene eseguito `switch type v`, `case int`, `? 1`, `case t`, `? 2`, `end`
- **THEN** l'esecuzione fallisce con `switch type: 3 is not a type`

#### Scenario: case non provato
- **WHEN** con `var int t := 3` e `v` uguale a `5` viene eseguito lo stesso `switch type`
- **THEN** viene stampato `1` senza errori

#### Scenario: una classe generica senza argomenti
- **WHEN** è dichiarata `class [T] mia` e con `v` uguale a `"a"` viene eseguito `switch type v`, `case int`, `? 1`, `case mia`, `? 2`, `end`
- **THEN** l'esecuzione fallisce con `class <modulo>.mia is generic: give its type arguments`

### Requirement: Sintassi separata da switch
In uno `switch type` i `case` SHALL accettare solo espressioni di tipo e `nil`; nello `switch` per valore
restano le costanti. Una costante in uno `switch type` e un tipo in uno `switch` per valore SHALL essere
errori di sintassi. Il p-code dello `switch` per valore SHALL restare identico.

#### Scenario: costante in uno switch type
- **WHEN** si compila `switch type v`, `case 1`, `end`
- **THEN** il compilatore segnala un errore di sintassi ed esce con codice diverso da 0

#### Scenario: tipo in uno switch per valore
- **WHEN** si compila `switch v`, `case int`, `end`
- **THEN** il compilatore segnala un errore di sintassi ed esce con codice diverso da 0

### Requirement: I rami sono blocchi
I rami di `switch type` (`case` ed `else`) SHALL essere blocchi, con le regole delle variabili di
blocco, e la sua esecuzione SHALL lasciare la pila alla profondità che aveva prima del selettore, in
ogni ramo e anche senza corrispondenze.

#### Scenario: stesso nome in due rami
- **WHEN** il ramo `case int` dichiara `var int x := v` e il ramo `case str` dichiara `var str x := v`, e lo `switch type` è eseguito in un ciclo su `[1, "a", 2]`
- **THEN** la compilazione riesce e ogni giro stampa il valore del suo ramo

### Requirement: Il pcode CASE_TYPE
Ogni tipo di un `case` SHALL compilare nel p-code del tipo seguito da `CASE_TYPE <label>`, che toglie il
tipo dalla pila e salta al ramo se il selettore, che resta sulla pila, gli appartiene; `case nil` SHALL
compilare in `NIL` e `CASE <label>`.

#### Scenario: listato
- **WHEN** si compila `switch type v`, `case int, nil`, `? 1`, `end` e si legge il p-code con `./cpl2-asm`
- **THEN** il listato contiene `INT_TYPE`, `CASE_TYPE <n>`, `NIL`, `CASE <n>` con la stessa label
