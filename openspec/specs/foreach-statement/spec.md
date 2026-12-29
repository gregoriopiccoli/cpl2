# foreach-statement Specification

## Purpose

Definisce la semantica dello statement `for each v[,k] in <collezione> [with <condizione>] ... end`
di cpl2 su array, dizionari e tuple: ordine di visita, variabili di valore e di chiave locali,
filtro `with` e comportamento del programma compilato che lo contiene.

## Requirements

### Requirement: Ciclo sugli elementi di un array

Un `for each v in a` con `a` array SHALL eseguire il corpo una volta per ogni elemento, in ordine
di indice crescente, con `v` che contiene l'elemento corrente.

#### Scenario: Array di interi

- **WHEN** viene eseguito `for each i in [1,2,3]` con un corpo che stampa `i`
- **THEN** vengono stampati `1`, `2`, `3`, uno per riga

#### Scenario: Array vuoto

- **WHEN** viene eseguito `for each i in []` con un corpo che stampa `i`, seguito da `? 'fine'`
- **THEN** viene stampato solo `fine`

### Requirement: Indice dell'array nella seconda variabile

Un `for each v,k in a` con `a` array SHALL assegnare a `k`, a ogni iterazione, l'indice `int`
dell'elemento corrente, partendo da 0, lo stesso indice con cui `a[k]` restituisce `v`.

#### Scenario: Array con indice

- **WHEN** con `a:=[1,2,3]` viene eseguito `for each i,k in a` con un corpo che stampa
  `'a[',k,']=',i`
- **THEN** vengono stampati `a[0]=1`, `a[1]=2`, `a[2]=3`

### Requirement: Ciclo sui valori di un dizionario

Un `for each v in d` con `d` dizionario SHALL eseguire il corpo una volta per ogni coppia, con `v`
che contiene il valore. Ogni coppia SHALL essere visitata esattamente una volta; l'ordine di
visita non è specificato.

#### Scenario: Dizionario senza chiave

- **WHEN** con `d:={"alfa":100,"beta":200}` viene eseguito `for each i in d` con un corpo che
  stampa `i`
- **THEN** vengono stampati `100` e `200`, ciascuno una volta, in un ordine qualsiasi

#### Scenario: Dizionario vuoto

- **WHEN** viene eseguito `for each i in {}` con un corpo che stampa `i`, seguito da `? 'fine'`
- **THEN** viene stampato solo `fine`

### Requirement: Chiave del dizionario nella seconda variabile

Un `for each v,k in d` con `d` dizionario SHALL assegnare a `k` la chiave della coppia corrente
come valore `str`, cioè il testo con cui la chiave è memorizzata nel dizionario.

#### Scenario: Dizionario con chiave

- **WHEN** con `d:={"alfa":100}` viene eseguito `for each i,s in d` con un corpo che stampa
  `'d["',s,'"]=',i`
- **THEN** viene stampato `d["alfa"]=100`

#### Scenario: Chiave non stringa

- **WHEN** con `d:={1:'uno'}` viene eseguito `for each v,k in d` con `k` dichiarata `str`
- **THEN** `k` vale la stringa `1`

### Requirement: Chiavi del dizionario fissate all'inizio del ciclo

Le chiavi visitate SHALL essere quelle presenti nel dizionario quando il ciclo comincia: una chiave
aggiunta nel corpo non SHALL essere visitata. Il valore assegnato alla variabile SHALL essere
quello che la chiave ha nel momento in cui viene visitata.

#### Scenario: Chiave aggiunta nel corpo

- **WHEN** con `d:={"a":1}` viene eseguito `for each v,k in d` con un corpo che stampa `k` ed
  esegue `d["b"]:=2`
- **THEN** viene stampato solo `a`

#### Scenario: Valore cambiato prima della visita

- **WHEN** con `d:={"a":1,"b":2}` viene eseguito `for each v,k in d` con un corpo che somma `v` a
  un totale ed esegue `d["a"]:=10` e `d["b"]:=20`
- **THEN** il totale finale vale `1+20` oppure `2+10`, secondo l'ordine di visita, cioè `21` o `12`

### Requirement: Ciclo sugli elementi di una tupla

Un `for each v in t` con `t` tupla SHALL eseguire il corpo una volta per ogni elemento, in ordine
di posizione, con `v` che contiene l'elemento corrente.

#### Scenario: Tupla eterogenea

- **WHEN** con `t:=|1,2,"t"|` e `var any v` viene eseguito `for each v in t` con un corpo che
  stampa `v`
- **THEN** vengono stampati `1`, `2`, `t`

### Requirement: Le tuple non hanno chiave

La forma a due variabili `for each v,k in t` con `t` tupla SHALL interrompere il programma con un
errore a runtime prima della prima iterazione.

#### Scenario: Tupla con chiave

- **WHEN** viene eseguito `for each v,k in |1,2|`
- **THEN** il corpo non viene eseguito e il programma si interrompe con un messaggio d'errore e
  codice di uscita diverso da 0

### Requirement: Solo collezioni iterabili

Un valore che non è un array, un dizionario, una tupla, un'enum, un generatore, uno `zip.Zip`, un `File`, un `MemFile`, un `Pipe` o
un'istanza di una classe che dichiara `Iterable` SHALL interrompere il programma con un errore a runtime prima della prima iterazione.

#### Scenario: Ciclo su un intero

- **WHEN** viene eseguito `for each i in 5`
- **THEN** il corpo non viene eseguito e il programma si interrompe con un messaggio d'errore

#### Scenario: Ciclo su una stringa

- **WHEN** viene eseguito `for each c in 'abc'`
- **THEN** il corpo non viene eseguito e il programma si interrompe con un messaggio d'errore

### Requirement: Variabili del for each locali

Nella forma senza tipo la variabile del valore e, se presente, quella della chiave SHALL essere già
dichiarate nel contesto corrente (il modulo per il codice di livello esterno, la funzione o procedura
per il suo corpo). Un nome non dichiarato nel contesto corrente, anche se visibile da un livello
superiore, SHALL interrompere il programma con un errore che lo nomina, prima della prima iterazione.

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

### Requirement: Variabili dichiarate dal for each

Nella forma con il tipo (`for each int v, int k in ...`) le variabili SHALL essere dichiarate dal
`for each` stesso (capability `loop-variable-declaration`).

#### Scenario: Variabili dichiarate dal for each

- **WHEN** viene eseguito `for each int j, int k in [1,2]` senza che `j` e `k` siano mai stati
  dichiarati
- **THEN** il ciclo viene eseguito normalmente

### Requirement: Assegnazione con il controllo di tipo

Valore e chiave SHALL essere assegnati alle variabili con le stesse regole di un'assegnazione
`:=`, compreso il controllo del tipo dichiarato quando è attivo `--typecheck`.

#### Scenario: Tipo incompatibile con --typecheck

- **WHEN** con `--typecheck` e `var int i` viene eseguito `for each i in ['a']`
- **THEN** il programma si interrompe con l'errore di tipo che nomina `i`

### Requirement: Filtro with

Con `with <condizione>` la condizione SHALL essere valutata a ogni elemento dopo l'assegnazione di
valore e chiave; se vale `false` il corpo SHALL essere saltato per quell'elemento e il ciclo
prosegue col successivo. Una condizione non `bool` SHALL interrompere il programma con un errore.

#### Scenario: Array con with

- **WHEN** viene eseguito `for each i in [1,2,3] with i>1` con un corpo che stampa `i`
- **THEN** vengono stampati `2`, `3`

#### Scenario: Filtro sulla chiave

- **WHEN** viene eseguito `for each v,k in [10,20,30] with k<>1` con un corpo che stampa `v`
- **THEN** vengono stampati `10`, `30`

#### Scenario: Condizione non booleana

- **WHEN** viene eseguito `for each i in [1] with i`
- **THEN** il corpo non viene eseguito e il programma si interrompe con un messaggio d'errore

### Requirement: Collezione valutata una sola volta

L'espressione della collezione SHALL essere valutata esattamente una volta, prima della prima
iterazione; riassegnare nel corpo la variabile che la conteneva non SHALL cambiare gli elementi
visitati.

#### Scenario: Variabile della collezione riassegnata

- **WHEN** con `a:=[1,2,3]` viene eseguito `for each i in a` con un corpo che stampa `i` ed esegue
  `a:=[9]`
- **THEN** vengono stampati `1`, `2`, `3`

#### Scenario: Collezione con effetti collaterali

- **WHEN** la collezione è la chiamata di una funzione che stampa `chiamata` e restituisce
  `[1,2]`
- **THEN** `chiamata` viene stampato una sola volta e il corpo viene eseguito due volte

### Requirement: Variabili non influenzano la visita

Assegnare un altro valore alla variabile del valore o della chiave dentro il corpo SHALL non
cambiare l'elemento visitato all'iterazione successiva.

#### Scenario: Assegnazione all'indice nel corpo

- **WHEN** viene eseguito `for each v,k in [1,2,3]` con un corpo che stampa `v` ed esegue `k:=10`
- **THEN** vengono stampati `1`, `2`, `3`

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

### Requirement: Cicli annidati e stack invariato

Un `for each` SHALL poter contenere altri `for each`, `for` e statement di controllo, anche sulla
stessa collezione, e la sua esecuzione completa SHALL lasciare lo stack di esecuzione alla stessa
profondità che aveva prima.

#### Scenario: Prodotto cartesiano

- **WHEN** viene eseguito `for each i in [1,2]` con dentro `for each j in [10,20]` che stampa
  `i*j`
- **THEN** vengono stampati `10`, `20`, `20`, `40` e il programma termina con codice 0 e lo stack
  svuotato

#### Scenario: For each dentro una procedura chiamata più volte

- **WHEN** una procedura con una variabile locale esegue un `for each` e viene chiamata due volte
- **THEN** entrambe le chiamate eseguono il ciclo completo e il programma termina con codice 0

### Requirement: For each compilabile ed eseguibile

Un sorgente che contiene un `for each` in una delle quattro forme SHALL compilare senza errori e il
suo p-code SHALL essere eseguito senza l'errore `pcode not implemented`.

#### Scenario: Cinque for each

- **WHEN** viene compilato ed eseguito un programma che, con `a:=[1,2,3]` e
  `d:={"alfa":100,"beta":200}`, esegue `for each i,k in a` stampando `'a[',k,']=',i`,
  `for each i in d` stampando `i`, `for each i,s in d` stampando `'d["',s,'"]=',i`,
  `for each v in |1,2,"t"|` stampando `v` e `for each i in [1,2,3] with i>1` stampando `i`
- **THEN** il compilatore esce con codice 0 e l'esecuzione stampa `a[0]=1`..`a[2]=3`, poi `100`
  e `200` in un ordine qualsiasi, poi `d["alfa"]=100` e `d["beta"]=200` in un ordine qualsiasi,
  poi `1`, `2`, `t`, `2`, `3`

### Requirement: Ciclo sui valori di un'enum
`for each v in e` con `e` enum SHALL assegnare a `v` i valori dell'enum in ordine di
dichiarazione; un'enum non ha chiave e la forma `for each v,k in e` SHALL interrompere il
programma con un errore a runtime prima della prima iterazione.

#### Scenario: Valori in ordine
- **WHEN** viene eseguito `for each v in alfa` con `enum alfa a1,a2` e il corpo stampa `v`
- **THEN** vengono stampati `alfa.a1` e `alfa.a2`

#### Scenario: Enum con chiave
- **WHEN** viene eseguito `for each v,k in alfa`
- **THEN** il corpo non viene eseguito e il programma si interrompe con un messaggio d'errore

### Requirement: Chiusura con while

Con `while <condizione>` nella testa la condizione SHALL essere valutata a ogni elemento dopo l'assegnazione di valore e chiave, prima del filtro `with` e del
corpo; se vale `false` il ciclo SHALL finire senza eseguire il corpo e senza prendere altri elementi. Una condizione non `bool` SHALL essere un errore a
runtime.

#### Scenario: chiusura al primo falso
- **WHEN** viene eseguito `for each int v in [1,2,9,3] while v < 5` con un corpo che stampa `v`
- **THEN** vengono stampati `1`, `2`

#### Scenario: condizione non booleana
- **WHEN** viene eseguito `for each int v in [1] while v`
- **THEN** il programma si interrompe con `the condition is not a bool: 1`

### Requirement: Chiusura con until

Con `until <condizione>` nella testa la condizione SHALL essere valutata dopo ogni esecuzione del corpo; se vale `true` il ciclo SHALL finire senza prendere
altri elementi. SHALL non essere valutata per un elemento saltato dal filtro. Un suo errore SHALL riportare la riga della testa.

#### Scenario: chiusura decisa dal corpo
- **WHEN** con `s` uguale a 0 viene eseguito `for each int v in [4,5,6,7] until s > 8` con un corpo che esegue `s := s + v`
- **THEN** alla fine `s` vale `9`

#### Scenario: elemento saltato
- **WHEN** viene eseguito `for each int v in [1,2,3] with v <> 2 until v = 2` con un corpo che stampa `v`
- **THEN** vengono stampati `1`, `3`

### Requirement: Le clausole della testa insieme

`with`, `while` e `until` SHALL potersi scrivere in qualunque ordine, ciascuna al massimo una volta, con lo stesso significato. Una clausola ripetuta SHALL
essere un errore di compilazione.

#### Scenario: with scritto prima di while
- **WHEN** viene eseguito `for each int v in [7,8,100,14] with v mod 7 = 0 while v < 100` con un corpo che stampa `v`
- **THEN** viene stampato solo `7`

#### Scenario: ripetizione
- **WHEN** la testa e' `for each int v in a while v < 5 while v > 0`
- **THEN** l'errore e' `'while' is repeated`

### Requirement: Nomi visibili nelle clausole di chiusura

`while` e `until` SHALL vedere le variabili del ciclo e i nomi visibili fuori dal ciclo, non le variabili dichiarate nel corpo.

#### Scenario: variabile del corpo
- **WHEN** la testa e' `for each int v in [1] until k = 1` e `k` e' dichiarata solo nel corpo
- **THEN** a runtime l'errore e' `k name not found`

### Requirement: Variabili dopo una chiusura anticipata

Una variabile del ciclo dichiarata fuori SHALL contenere, dopo il ciclo, l'elemento che ha reso falso il `while` o l'ultimo elaborato prima della chiusura
con `until`.

#### Scenario: while
- **WHEN** con `var int v` viene eseguito `for each v in [1,2,9,3] while v < 5` e poi `? v`
- **THEN** viene stampato `9`

### Requirement: Ciclo sugli elementi di un generatore

`for each`, le comprensioni e i quantificatori SHALL accettare un generatore, chiedendo un elemento per giro. Un generatore contenuto in una variabile SHALL riprendere da dov'era e non
SHALL essere chiuso alla fine del ciclo.

#### Scenario: generatore infinito
- **WHEN** viene valutato `[v for each int v in pari() while v < 7]`
- **THEN** il risultato e' `[0,2,4,6]`

#### Scenario: due cicli sullo stesso generatore
- **WHEN** `g` e' `pari()`, viene eseguito `for each int v in g until v = 2` e poi `? g.Next()`
- **THEN** viene stampato `4`

### Requirement: I generatori non hanno chiave

Una seconda variabile su un generatore SHALL essere l'errore a runtime `<k>: generators have no key`.

#### Scenario: due variabili
- **WHEN** viene eseguito `for each int v, int k in pari()`
- **THEN** l'errore e' `k: generators have no key`

### Requirement: Ciclo sulle righe di un file

`for each` SHALL accettare un `File`, un `MemFile` e un `Pipe` aperti in lettura, dando le righe che restano come `Read()`.

#### Scenario: un file
- **WHEN** un file ha le righe `a` e `b`, e il programma lo apre e lo scorre con `for each str! r in f`
- **THEN** il corpo gira due volte, con `a` e `b`, e il file resta aperto

#### Scenario: un file chiuso
- **WHEN** si scorre un `File` chiuso
- **THEN** e' l'errore che dice che il file non e' aperto in lettura
