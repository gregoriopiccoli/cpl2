# interpreter-pcodes Specification

## Purpose

Descrive come l'interprete esegue i singoli p-code implementati: effetti sullo stack di esecuzione, oggetti prodotti e comportamento osservabile. Copre i p-code dei tipi (`PROC_TYPE`, `FUNC_TYPE`, `BOOL_TYPE`, `OR_TYPE`, `DATE_TYPE`, `FLOAT_TYPE`, `WITH_TYPE`), delle costanti, di tuple, `import`, `switch`, `for`, `for each`, comprehension, `is` e dell'aritmetica; altri p-code hanno la propria specifica.

## Requirements

### Requirement: Esecuzione del p-code PROC_TYPE

L'interprete SHALL eseguire il p-code `PROC_TYPE`, il cui operando intero N è il numero di tipi dei parametri, consumando i N tipi in cima allo stack di esecuzione e lasciando al loro posto un unico oggetto tipo che rappresenta il tipo proc con quei N parametri, nell'ordine in cui erano sullo stack.

#### Scenario: Tipo proc con parametri

- **WHEN** viene eseguito `PROC_TYPE` con operando 2 quando lo stack di esecuzione contiene i tipi `int` e `str`
- **THEN** lo stack di esecuzione contiene un solo oggetto tipo proc con parametri `(int, str)`

#### Scenario: Tipo proc senza parametri

- **WHEN** viene eseguito `PROC_TYPE` con operando 0
- **THEN** lo stack di esecuzione contiene un solo oggetto tipo proc senza parametri

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `PROC_TYPE` con operando N su uno stack di esecuzione con N tipi in cima
- **THEN** la profondità dello stack diminuisce di N-1 e il tipo proc risiede in cima

### Requirement: Rappresentazione stampabile del tipo proc

L'oggetto tipo prodotto da `PROC_TYPE` SHALL avere una rappresentazione testuale che elenca i tipi dei parametri separati da virgola, nel formato `(t1, t2, ...)`, e `()` quando il tipo non ha parametri.

#### Scenario: Stampa di un tipo proc con parametri

- **WHEN** viene stampato un tipo proc con parametri `int` e `str`
- **THEN** la rappresentazione testuale è `(int, str)`

#### Scenario: Stampa di un tipo proc senza parametri

- **WHEN** viene stampato un tipo proc senza parametri
- **THEN** la rappresentazione testuale è `()`

### Requirement: Sicurezza GC del tipo proc

L'oggetto tipo prodotto da `PROC_TYPE` SHALL rendere raggiungibili per il garbage collector tutti i tipi dei parametri che lo compongono durante la marcatura.

#### Scenario: Marcatura dei tipi dei parametri

- **WHEN** il garbage collector marca un tipo proc marcato come raggiungibile
- **THEN** anche tutti i tipi dei suoi parametri risultano marcati o già raggiungibili

### Requirement: PROC_TYPE non è più un p-code non implementato

L'interprete SHALL riconoscere `PROC_TYPE` nella fabbrica dei p-code: l'esecuzione di un `.pcd` che contiene `PROC_TYPE` non SHALL terminare con l'errore `pcode not implemented`.

#### Scenario: Programma cpl2 che dichiara un tipo proc

- **WHEN** viene eseguito un `.pcd` compilato da un sorgente che dichiara una variabile di tipo proc
- **THEN** il programma si esegue senza l'errore `pcode not implemented`

### Requirement: Esecuzione del p-code FUNC_TYPE

L'interprete SHALL eseguire il p-code `FUNC_TYPE`, il cui operando intero N è il numero di tipi dei parametri. Lo stack di esecuzione contiene il tipo di ritorno seguito dai N tipi dei parametri; il p-code li consuma tutti e lascia in cima un unico oggetto tipo che rappresenta il tipo func, con il tipo di ritorno e i parametri nell'ordine in cui erano sullo stack.

#### Scenario: Tipo func con parametri

- **WHEN** viene eseguito `FUNC_TYPE` con operando 2 quando lo stack contiene i tipi `int` (ritorno), `int` e `str` (parametri)
- **THEN** lo stack contiene un solo oggetto tipo func con tipo di ritorno `int` e parametri `(int, str)`

#### Scenario: Tipo func senza parametri

- **WHEN** viene eseguito `FUNC_TYPE` con operando 0 quando lo stack contiene il tipo di ritorno `str`
- **THEN** lo stack contiene un solo oggetto tipo func con tipo di ritorno `str` e nessun parametro

#### Scenario: Effetto sullo stack del FUNC_TYPE

- **WHEN** viene eseguito `FUNC_TYPE` con operando N su uno stack con N+1 tipi in cima (tipo di ritorno più i parametri)
- **THEN** la profondità dello stack diminuisce di N e il tipo func risiede in cima

### Requirement: Rappresentazione stampabile del tipo func

L'oggetto tipo prodotto da `FUNC_TYPE` SHALL avere una rappresentazione testuale nel formato `(ritorno:p1, p2, ...)`, con i tipi dei parametri separati da virgola, e `(ritorno:)` quando il tipo non ha parametri.

#### Scenario: Stampa di un tipo func con parametri

- **WHEN** viene stampato un tipo func con ritorno `int` e parametri `str`, `int`
- **THEN** la rappresentazione testuale è `(int:str, int)`

#### Scenario: Stampa di un tipo func senza parametri

- **WHEN** viene stampato un tipo func con ritorno `str` e nessun parametro
- **THEN** la rappresentazione testuale è `(str:)`

### Requirement: Sicurezza GC del tipo func

L'oggetto tipo prodotto da `FUNC_TYPE` SHALL rendere raggiungibili per il garbage collector sia il tipo di ritorno sia tutti i tipi dei parametri durante la marcatura.

#### Scenario: Marcatura di ritorno e parametri

- **WHEN** il garbage collector marca un tipo func marcato come raggiungibile
- **THEN** anche il tipo di ritorno e tutti i tipi dei parametri risultano marcati o già raggiungibili

### Requirement: FUNC_TYPE non è più un p-code non implementato

L'interprete SHALL riconoscere `FUNC_TYPE` nella fabbrica dei p-code: l'esecuzione di un `.pcd` che contiene `FUNC_TYPE` non SHALL terminare con l'errore `pcode not implemented`.

#### Scenario: Programma cpl2 che dichiara un tipo func

- **WHEN** viene eseguito un `.pcd` compilato da un sorgente che dichiara una variabile di tipo func
- **THEN** il programma si esegue senza l'errore `pcode not implemented`

### Requirement: Esecuzione del p-code BOOL_TYPE

L'interprete SHALL eseguire il p-code `BOOL_TYPE`, p-code senza operando, spingendo in cima allo stack di esecuzione l'oggetto tipo che rappresenta il tipo bool.

#### Scenario: Tipo bool

- **WHEN** viene eseguito `BOOL_TYPE`
- **THEN** lo stack di esecuzione contiene in cima l'oggetto tipo bool

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `BOOL_TYPE` con lo stack di esecuzione a una certa profondità
- **THEN** la profondità dello stack aumenta di 1 e il tipo bool risiede in cima

### Requirement: Rappresentazione stampabile del tipo bool

L'oggetto tipo prodotto da `BOOL_TYPE` SHALL avere la rappresentazione testuale `bool`.

#### Scenario: Stampa del tipo bool

- **WHEN** viene stampato l'oggetto tipo bool
- **THEN** la rappresentazione testuale è `bool`

### Requirement: Sicurezza GC del tipo bool

L'oggetto tipo bool SHALL sopravvivere alle raccolte del garbage collector mentre è referenziato (per esempio sullo stack di esecuzione) e SHALL essere rilasciato alla fine dell'esecuzione insieme agli altri oggetti di sistema.

#### Scenario: Raccolta con il tipo bool sullo stack

- **WHEN** il garbage collector esegue una raccolta mentre un oggetto tipo bool è sullo stack di esecuzione
- **THEN** l'oggetto tipo bool sopravvive e resta utilizzabile

#### Scenario: Rilascio alla fine dell'esecuzione

- **WHEN** l'interprete rilascia gli oggetti di sistema a fine esecuzione
- **THEN** anche l'oggetto tipo bool viene rilasciato

### Requirement: BOOL_TYPE non è più un p-code non implementato

L'interprete SHALL riconoscere `BOOL_TYPE` nella fabbrica dei p-code: l'esecuzione di un `.pcd` che contiene `BOOL_TYPE` non SHALL terminare con l'errore `pcode not implemented`.

#### Scenario: Programma cpl2 che dichiara un tipo bool

- **WHEN** viene eseguito un `.pcd` compilato da un sorgente che dichiara una variabile di tipo bool
- **THEN** il programma si esegue senza l'errore `pcode not implemented`

### Requirement: Esecuzione del p-code OR_TYPE

L'interprete SHALL eseguire il p-code `OR_TYPE`, il cui operando intero N (sempre almeno 2, come garantito dalla grammatica) è il numero di alternative del tipo, consumando i N tipi in cima allo stack di esecuzione e lasciando al loro posto un unico oggetto tipo che rappresenta il tipo or con quelle N alternative, nell'ordine in cui erano sullo stack.

#### Scenario: Tipo or con due alternative

- **WHEN** viene eseguito `OR_TYPE` con operando 2 quando lo stack di esecuzione contiene i tipi `int` e `str`
- **THEN** lo stack di esecuzione contiene un solo oggetto tipo or con alternative `int` e `str`

#### Scenario: Tipo or con tre alternative

- **WHEN** viene eseguito `OR_TYPE` con operando 3 quando lo stack di esecuzione contiene i tipi `int`, `str` e `bool`
- **THEN** lo stack di esecuzione contiene un solo oggetto tipo or con alternative `int`, `str` e `bool`

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `OR_TYPE` con operando N su uno stack di esecuzione con N tipi in cima
- **THEN** la profondità dello stack diminuisce di N-1 e il tipo or risiede in cima

### Requirement: Rappresentazione stampabile del tipo or

L'oggetto tipo prodotto da `OR_TYPE` SHALL avere una rappresentazione testuale che elenca le alternative separate dal carattere `|`, nel formato `t1|t2|...`.

#### Scenario: Stampa di un tipo or

- **WHEN** viene stampato un tipo or con alternative `int` e `str`
- **THEN** la rappresentazione testuale è `int|str`

### Requirement: Sicurezza GC del tipo or

L'oggetto tipo prodotto da `OR_TYPE` SHALL rendere raggiungibili per il garbage collector tutti i tipi delle alternative che lo compongono durante la marcatura.

#### Scenario: Marcatura delle alternative

- **WHEN** il garbage collector marca un tipo or marcato come raggiungibile
- **THEN** anche tutti i tipi delle sue alternative risultano marcati o già raggiungibili

### Requirement: OR_TYPE non è più un p-code non implementato

L'interprete SHALL riconoscere `OR_TYPE` nella fabbrica dei p-code: l'esecuzione di un `.pcd` che contiene `OR_TYPE` non SHALL terminare con l'errore `pcode not implemented`.

#### Scenario: Programma cpl2 che dichiara un tipo or

- **WHEN** viene eseguito un `.pcd` compilato da un sorgente che dichiara una variabile di tipo alternativo (per esempio `var int|str o` in `q.cpl`)
- **THEN** il programma si esegue senza l'errore `pcode not implemented` e arriva alla fine con exit 0

### Requirement: Esecuzione del p-code TUPLE

L'interprete SHALL eseguire il p-code `TUPLE`, il cui operando intero N (almeno 1, come garantito dalla grammatica) è il numero di elementi, consumando i N valori in cima allo stack di esecuzione e lasciando al loro posto un unico oggetto valore tuple contenente quegli N elementi, nell'ordine in cui erano sullo stack.

#### Scenario: Costante tuple con tre elementi

- **WHEN** viene eseguito `TUPLE` con operando 3 quando lo stack di esecuzione contiene `10`, `"alfa"` e `true`
- **THEN** lo stack di esecuzione contiene un solo oggetto valore tuple con elementi `10`, `alfa`, `true` in quell'ordine

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `TUPLE` con operando N su uno stack di esecuzione con N valori in cima
- **THEN** la profondità dello stack diminuisce di N-1 e l'oggetto valore tuple risiede in cima

#### Scenario: Un solo elemento

- **WHEN** viene eseguito `TUPLE` con operando 1
- **THEN** lo stack contiene un oggetto valore tuple con quell'unico elemento

### Requirement: Rappresentazione stampabile del valore tuple

L'oggetto valore tuple SHALL avere una rappresentazione testuale nel formato `|v1,v2,...|`: elementi separati da virgola, senza spazi, racchiusi dalle barre verticali usate nella sintassi della costante.

#### Scenario: Stampa di un valore tuple

- **WHEN** viene stampato un valore tuple con elementi `10`, `beta`, `true`
- **THEN** la rappresentazione testuale è `|10,beta,true|`

#### Scenario: Stampa dopo la lettura di un elemento

- **WHEN** un programma esegue `? t` su una variabile tuple assegnata con `|10,"alfa",true|` e nessuna modifica successiva
- **THEN** viene stampato `|10,alfa,true|`

### Requirement: Sicurezza GC del valore tuple

L'oggetto valore tuple SHALL rendere raggiungibili per il garbage collector tutti gli elementi che lo compongono durante la marcatura.

#### Scenario: Marcatura degli elementi

- **WHEN** il garbage collector marca un valore tuple raggiungibile
- **THEN** anche tutti i suoi elementi risultano marcati o già raggiungibili

### Requirement: Esecuzione del p-code STORESLICE

L'interprete SHALL eseguire il p-code `STORESLICE`, che riceve sullo stack di esecuzione il contenitore, l'indice e il valore (in quest'ordine, con il valore in cima): SHALL assegnare il valore all'elemento indicato del contenitore tramite l'interfaccia di scrittura per slice e SHALL lasciare il valore assegnato in cima allo stack, consumando contenitore e indice.

#### Scenario: Assegnamento in un valore tuple

- **WHEN** viene eseguito `STORESLICE` quando lo stack contiene un valore tuple con almeno due elementi, l'indice `1` e il valore `"beta"`
- **THEN** l'elemento in posizione 1 del tuple contiene `"beta"` e in cima allo stack resta `"beta"`

#### Scenario: Assegnamento in un array o in un dizionario

- **WHEN** viene eseguito `STORESLICE` con un array e un indice intero, oppure con un dizionario e una chiave
- **THEN** l'elemento o la chiave indicata assume il valore assegnato

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `STORESLICE` su uno stack con contenitore, indice e valore in cima
- **THEN** la profondità dello stack diminuisce di 2 e il valore assegnato risiede in cima

### Requirement: TUPLE non è più un p-code non implementato

L'interprete SHALL riconoscere `TUPLE` nella fabbrica dei p-code: l'esecuzione di un `.pcd` che contiene `TUPLE` non SHALL terminare con l'errore `pcode not implemented`.

#### Scenario: Programma cpl2 con una costante tuple

- **WHEN** viene eseguito `q.pcd`, compilato da un sorgente che assegna una costante `|...|` a una variabile tuple
- **THEN** il programma si esegue senza l'errore `pcode not implemented` e arriva alla fine con exit 0

### Requirement: STORESLICE non è più un p-code non implementato

L'interprete SHALL riconoscere `STORESLICE` nella fabbrica dei p-code: l'esecuzione di un `.pcd` che contiene `STORESLICE` non SHALL terminare con l'errore `pcode not implemented`.

#### Scenario: Programma cpl2 con l'assegnamento di un elemento

- **WHEN** viene eseguito un `.pcd` compilato da un sorgente che contiene `a[1]:=9` su un array, una riga equivalente su un dizionario o `t[1]:="beta"` su un tuple
- **THEN** il programma si esegue senza l'errore `pcode not implemented` e l'elemento assume il valore assegnato

### Requirement: PARM_DEFAULT e ENDPARM_DEFAULT non sono più p-code non implementati

L'interprete SHALL riconoscere `PARM_DEFAULT` e `ENDPARM_DEFAULT` nella fabbrica dei p-code: definire e chiamare una proc o una func che usa parametri con valore di default non SHALL terminare con l'errore `pcode not implemented`.

#### Scenario: Programma cpl2 con proc con parametro di default

- **WHEN** viene eseguito un `.pcd` compilato da un sorgente che dichiara `proc p3(int i:=100)` e la chiama senza argomenti
- **THEN** il programma si esegue senza l'errore `pcode not implemented` e arriva alla fine con exit 0

#### Scenario: Programma cpl2 con func con parametro di default

- **WHEN** viene eseguito un `.pcd` compilato da un sorgente che dichiara una func con un parametro inizializzato e la chiama senza quel parametro
- **THEN** il programma si esegue senza l'errore `pcode not implemented`

### Requirement: Registrazione del parametro con default e salto dell'espressione alla definizione

Durante la creazione della lista dei parametri di una proc o func, `PARM_DEFAULT` SHALL registrare il parametro consumando il tipo dalla cima dello stack come fa `PARM`, e l'espressione di default che segue SHALL essere saltata fino a `ENDPARM_DEFAULT` senza essere valutata alla definizione.

#### Scenario: Definizione con espressione di default non valutabile

- **WHEN** un sorgente definisce una proc il cui parametro di default referenzia un nome inesistente e la chiamata passa quel parametro
- **THEN** la definizione della proc riesce senza errori e la chiamata si esegue regolarmente

### Requirement: Valore di default calcolato alla chiamata per i parametri non passati

Quando un parametro con valore di default non riceve un valore dalla chiamata, l'interprete SHALL eseguire i p-code dell'espressione di default fino a `ENDPARM_DEFAULT`, nel contesto della chiamata, e SHALL assegnare al parametro il valore risultante.

#### Scenario: Default costante

- **WHEN** una proc dichiarata `proc p3(int i:=100)` viene chiamata senza argomenti
- **THEN** il parametro `i` vale `100`

#### Scenario: Espressione di default non costante

- **WHEN** una proc dichiarata `proc p(int a, int b:=a*2)` viene chiamata come `p(5)`
- **THEN** il parametro `a` vale `5` e il parametro `b` vale `10`

### Requirement: Valore passato usato al posto del default e espressione saltata

Quando un parametro con valore di default riceve un valore dalla chiamata, l'interprete SHALL assegnare al parametro il valore passato nello stack e SHALL saltare i p-code dell'espressione di default fino a `ENDPARM_DEFAULT`, senza valutarli.

#### Scenario: Chiamata che passa tutti i parametri

- **WHEN** una proc dichiarata `proc p3(int i:=100)` viene chiamata come `p3(7)`
- **THEN** il parametro `i` vale `7`

#### Scenario: Espressione di default che non viene valutata

- **WHEN** una proc ha un parametro con default che produrrebbe un errore a runtime (per esempio un nome inesistente) e la chiamata passa quel parametro
- **THEN** l'espressione di default non viene valutata e la chiamata si esegue regolarmente

### Requirement: Chiamata parziale posizionale con parametri di default

All'inizializzazione dei parametri SHALL valere l'ordine posizionale: i parametri a partire da sinistra ricevono i valori passati finché ce ne sono, e quelli successivi — se hanno un valore di default — lo assumono calcolando la rispettiva espressione.

#### Scenario: Chiamata che passa solo i primi parametri

- **WHEN** una proc dichiarata `proc p(int a, int b:=10, int c:=20)` viene chiamata come `p(1)`
- **THEN** `a` vale `1`, `b` vale `10` e `c` vale `20`

### Requirement: Esecuzione del p-code ENDPARM_DEFAULT

`ENDPARM_DEFAULT` SHALL terminare l'esecuzione della valutazione dell'espressione di default senza consumare né aggiungere valori sullo stack di esecuzione: il valore in cima, prodotto dall'espressione, resta il valore che l'interprete assegna al parametro.

#### Scenario: Fine della valutazione del default

- **WHEN** durante la chiamata l'espressione di default di un parametro non passato viene eseguita fino a `ENDPARM_DEFAULT`
- **THEN** la valutazione termina e il parametro assume il valore che era in cima allo stack

#### Scenario: Effetto sullo stack di ENDPARM_DEFAULT

- **WHEN** viene eseguito `ENDPARM_DEFAULT` con l'espressione valutata in cima allo stack
- **THEN** la profondità dello stack di esecuzione resta invariata e la cima resta il valore calcolato

### Requirement: Esecuzione del p-code IMPORTID

L'interprete SHALL eseguire il p-code `IMPORTID`, il cui operando stringa è un identificatore
di modulo: SHALL spingere in cima allo stack di esecuzione un oggetto stringa con esattamente
quel valore, lasciando invariato il resto dello stack.

#### Scenario: Singolo identificatore

- **WHEN** viene eseguito `IMPORTID a` su uno stack vuoto
- **THEN** lo stack contiene una sola stringa e il suo valore è `a`

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `IMPORTID a` con lo stack di esecuzione a una certa profondità
- **THEN** la profondità aumenta di 1 e la nuova stringa `a` è in cima

### Requirement: Esecuzione del p-code IMPORTIDX

L'interprete SHALL eseguire il p-code `IMPORTIDX`, il cui operando stringa è un identificatore:
SHALL spingere quell'identificatore come stringa e poi SHALL sostituire le due stringhe in cima
allo stack con una sola stringa ottenuta concatenando la precedente, un punto e la nuova, nell'ordine
`precedente + "." + identificatore`.

#### Scenario: Due componenti

- **WHEN** viene eseguito `IMPORTID a` seguito da `IMPORTIDX b`
- **THEN** lo stack contiene un'unica stringa `a.b`

#### Scenario: Tre componenti

- **WHEN** viene eseguito `IMPORTID a`, poi `IMPORTIDX b`, poi `IMPORTIDX c`
- **THEN** lo stack contiene un'unica stringa `a.b.c`

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `IMPORTIDX` quando lo stack ha già la stringa del componente precedente
- **THEN** la profondità dello stack resta invariata e la cima è la stringa concatenata

### Requirement: IMPORT carica i moduli e rimuove le stringhe

L'interprete SHALL eseguire `IMPORT` usando l'intero N del suo operando come numero di nomi
da consumare: SHALL caricare (o prendere dalla cache) ed eseguire, in ordine dal basso verso la
cima, il modulo nominato da ciascuna delle N stringhe in cima allo stack, quindi SHALL rimuoverle
lasciando intatto ciò che sta sotto di esse, senza stampare nulla. Per ogni modulo SHALL aggiungere
un simbolo con il nome dell'ultimo componente (`c` per `a.b.c`) che vale il contesto del modulo.

#### Scenario: Un solo modulo

- **WHEN** il programma esegue `import a`, dove il modulo `a` dichiara `var int x := 1`, e poi `? a.x`
- **THEN** l'output è `1` e il nome `a` non viene stampato dall'`import`

#### Scenario: Più moduli

- **WHEN** il programma esegue `import a, a.b.c` (`IMPORT 2` con `a` sotto `a.b.c`), dove `a/b/c`
  dichiara `var int y := 7`, e poi `? a.x, " ", c.y`
- **THEN** l'output è `1 7` ed entrambe le stringhe sono state rimosse dallo stack

#### Scenario: Stack pulito per il comando successivo

- **WHEN** il programma dichiara `var int z := 5`, esegue `import a` e poi `? z`
- **THEN** l'output è `5`: lo stack torna alla profondità che aveva prima di `IMPORTID`

### Requirement: IMPORT controlla i nomi sullo stack
`IMPORT` SHALL verificare che le N posizioni in cima allo stack contengano davvero stringhe e, in
caso contrario, SHALL sollevare un errore a runtime senza caricare nulla.

#### Scenario: Meno stringhe dell'operando

- **WHEN** un `.pcd` scritto a mano esegue `IMPORT 2` quando in cima allo stack c'è una sola stringa
- **THEN** l'esecuzione fallisce con `import with too few names on the stack` senza caricare nulla

#### Scenario: Nome che non è una stringa

- **WHEN** un `.pcd` scritto a mano esegue `IMPORT 2` con l'intero `5` sotto la stringa `a`
- **THEN** l'esecuzione fallisce con `import with a non string name`

### Requirement: Errori di IMPORT

Un modulo che non si può caricare SHALL essere l'errore a runtime `import failed: <modulo>`, e un
simbolo con un nome già presente nel contesto SHALL essere l'errore `<nome>: name already in
context`.

#### Scenario: Modulo assente

- **WHEN** il programma `m` esegue alla riga 1 `import zz` e non esiste `zz.pcd`
- **THEN** su stderr compaiono `cannot open p-code file: zz.pcd` e `m:1: import failed: zz`, e il
  codice di uscita è 1

#### Scenario: Stesso modulo importato due volte

- **WHEN** il programma `m` esegue `import a` alla riga 1 e di nuovo `import a` alla riga 2
- **THEN** l'esecuzione fallisce con `m:2: a: name already in context`

### Requirement: IMPORTID, IMPORTIDX e IMPORT non sono più p-code non implementati

L'interprete SHALL riconoscere `IMPORTID`, `IMPORTIDX` e `IMPORT` nella fabbrica dei p-code:
l'esecuzione di un `.pcd` che contiene un comando `import` senza `from` non SHALL terminare con
l'errore `pcode not implemented`.

#### Scenario: Programma cpl2 con import semplice

- **WHEN** viene eseguito il p-code compilato da un sorgente che contiene `import a` e il modulo `a`
  esiste
- **THEN** il programma si esegue senza l'errore `pcode not implemented` e termina con codice 0

#### Scenario: Programma cpl2 con nome puntato

- **WHEN** viene eseguito il p-code compilato da un sorgente che contiene `import a.b.c` seguito da
  `? c.y`, con il modulo `a/b/c` che dichiara `var int y := 7`
- **THEN** il programma si esegue senza l'errore `pcode not implemented` e stampa `7`

### Requirement: Esecuzione del p-code CASE

L'interprete SHALL eseguire il p-code `CASE`, il cui operando intero è una label, togliendo dalla
cima dello stack la costante del `case`, confrontandola con il selettore che sta subito sotto e
saltando alla label quando sono uguali. Il selettore SHALL restare in cima allo stack sia quando
il salto avviene sia quando non avviene.

#### Scenario: Costante uguale al selettore

- **WHEN** viene eseguito `CASE 5` con lo stack che contiene il selettore `2` e sopra la costante `2`
- **THEN** l'esecuzione prosegue dalla posizione della `LABEL 5` e in cima allo stack c'è il
  selettore `2`

#### Scenario: Costante diversa dal selettore

- **WHEN** viene eseguito `CASE 5` con lo stack che contiene il selettore `2` e sopra la costante `3`
- **THEN** l'esecuzione prosegue con il p-code successivo e in cima allo stack c'è il selettore `2`

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `CASE` su uno stack con selettore e costante in cima
- **THEN** la profondità dello stack diminuisce di 1, sia con salto sia senza

### Requirement: Confronto di CASE fra tipi diversi

Quando la costante e il selettore hanno tipi diversi, oppure il selettore è `nil`, `CASE` SHALL
considerarli non uguali e proseguire senza salto e senza sollevare errori. Per valori dello stesso
tipo (`int`, `str`, `bool`) SHALL usare la stessa uguaglianza dell'operatore `=`.

#### Scenario: Selettore int, costante stringa

- **WHEN** viene eseguito `CASE` con selettore `1` e costante `"1"`
- **THEN** non c'è salto e non viene sollevato alcun errore

#### Scenario: Selettore nil

- **WHEN** viene eseguito `CASE` con selettore `nil` e costante `0`
- **THEN** non c'è salto e non viene sollevato alcun errore

#### Scenario: Stringhe uguali

- **WHEN** viene eseguito `CASE` con selettore `"b"` e costante `"b"`
- **THEN** l'esecuzione salta alla label dell'operando

### Requirement: CASE non è un p-code non implementato

L'interprete SHALL riconoscere `CASE` nella fabbrica dei p-code: l'esecuzione di un `.pcd` che
contiene `CASE` non SHALL terminare con l'errore `pcode not implemented`.

#### Scenario: Programma cpl2 con switch

- **WHEN** viene eseguito un `.pcd` compilato da un sorgente che contiene uno `switch`
- **THEN** il programma si esegue senza l'errore `pcode not implemented`

### Requirement: Rappresentazione leggibile di CASE

Il p-code `CASE` SHALL avere il nome testuale `CASE`, così che `./cpl2-asm` lo mostri come
`CASE <label>` e la conversione inversa del listato lo riconosca.

#### Scenario: Listato di asm

- **WHEN** `./cpl2-asm` legge un `.pcd` che contiene il p-code `CASE` con operando 3
- **THEN** il listato contiene una riga `CASE 3`

### Requirement: Esecuzione del p-code UMINUS sugli interi

L'interprete SHALL eseguire il p-code `UMINUS`, che non ha operando, sostituendo il valore intero in
cima allo stack di esecuzione con un intero di valore opposto. La profondità dello stack SHALL
restare invariata.

#### Scenario: Negazione di una costante positiva

- **WHEN** viene eseguito il programma `? -5`
- **THEN** l'output è `-5`

#### Scenario: Negazione di un valore negativo

- **WHEN** viene eseguito il programma `? - -7`
- **THEN** l'output è `7`

#### Scenario: Negazione dello zero

- **WHEN** viene eseguito il programma `? -0`
- **THEN** l'output è `0`

#### Scenario: Negazione di un'espressione tra parentesi

- **WHEN** viene eseguito il programma `? -(2+3)`
- **THEN** l'output è `-5`

#### Scenario: Meno unario come operando di un'operazione binaria

- **WHEN** viene eseguito il programma `? 3 - -2`
- **THEN** l'output è `5`

#### Scenario: Precedenza rispetto alla moltiplicazione

- **WHEN** viene eseguito il programma `? -2*3`
- **THEN** l'output è `-6`

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `UMINUS` con un intero in cima allo stack
- **THEN** la profondità dello stack non cambia e in cima c'è l'intero negato

### Requirement: UMINUS non modifica l'operando

Il p-code `UMINUS` SHALL produrre un valore nuovo e SHALL lasciare invariato l'intero da cui parte,
sia quando proviene da una variabile sia quando proviene da una costante del programma eseguita
più volte.

#### Scenario: Variabile non modificata

- **WHEN** viene eseguito il programma `var int i:=4` seguito da `? -i` e poi da `? i`
- **THEN** l'output è `-4` seguito da `4`

#### Scenario: Costante rieseguita in un ciclo

- **WHEN** un ciclo esegue tre volte `? -5`
- **THEN** l'output è `-5` per tutte e tre le iterazioni

### Requirement: UMINUS su valori non interi

L'esecuzione di `UMINUS` su un valore che non è né un intero né un float (stringa, bool, nil,
array, dict, tuple, tipo, procedura, modulo) SHALL interrompere il programma con un errore di
runtime, senza produrre un valore.

#### Scenario: Meno unario su una stringa

- **WHEN** viene eseguito il programma `? -'a'`
- **THEN** l'esecuzione termina con l'errore `uminus not implemented` e non stampa alcun valore
  per quella riga

### Requirement: Esecuzione dei p-code FOR_TO e FOR_DOWNTO

L'interprete SHALL eseguire `FOR_TO` e `FOR_DOWNTO`, il cui operando stringa è il nome della
variabile di ciclo, con lo stack che contiene in cima inizio, fine e passo (il passo in cima):
SHALL togliere l'inizio, assegnarlo alla variabile e lasciare sullo stack fine e passo.

#### Scenario: Inizializzazione con to

- **WHEN** viene eseguito `FOR_TO i` con `i` dichiarata nel contesto corrente e lo stack che
  contiene `1`, `10`, `2`
- **THEN** `i` vale `1` e lo stack contiene `10` e sopra `2`

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `FOR_TO` o `FOR_DOWNTO` senza errori
- **THEN** la profondità dello stack diminuisce di 1

### Requirement: Controlli di FOR_TO e FOR_DOWNTO

`FOR_TO` e `FOR_DOWNTO` SHALL sollevare un errore a runtime, senza assegnare la variabile, quando
il nome non è dichiarato nel contesto corrente (anche se è visibile da un livello superiore),
quando inizio, fine o passo non sono `int`, o quando il passo non è strettamente positivo per
`FOR_TO` o strettamente negativo per `FOR_DOWNTO`.

#### Scenario: Nome non locale

- **WHEN** viene eseguito `FOR_TO i` in un contesto che non dichiara `i`, mentre il suo livello
  superiore la dichiara
- **THEN** viene sollevato un errore il cui messaggio contiene `i`

#### Scenario: Passo di segno sbagliato

- **WHEN** viene eseguito `FOR_DOWNTO i` con passo `1`
- **THEN** viene sollevato un errore

#### Scenario: Passo nullo

- **WHEN** viene eseguito `FOR_TO i` con passo `0`
- **THEN** viene sollevato un errore

#### Scenario: Valore non intero

- **WHEN** viene eseguito `FOR_TO i` con fine `nil`
- **THEN** viene sollevato un errore

### Requirement: Esecuzione del p-code FOR_TEST

L'interprete SHALL eseguire `FOR_TEST`, il cui operando intero è una label, con lo stack che
contiene fine, passo e in cima il valore corrente della variabile: SHALL togliere il valore e
saltare alla label quando il valore supera la fine nella direzione del passo (maggiore con passo
positivo, minore con passo negativo); altrimenti SHALL proseguire. Fine e passo restano sullo
stack. Un valore non `int` SHALL sollevare un errore.

#### Scenario: Dentro il limite

- **WHEN** viene eseguito `FOR_TEST 4` con lo stack `10`, `1`, `10`
- **THEN** l'esecuzione prosegue con il p-code successivo e lo stack contiene `10`, `1`

#### Scenario: Oltre il limite crescente

- **WHEN** viene eseguito `FOR_TEST 4` con lo stack `10`, `1`, `11`
- **THEN** l'esecuzione prosegue dalla posizione della `LABEL 4` e lo stack contiene `10`, `1`

#### Scenario: Oltre il limite decrescente

- **WHEN** viene eseguito `FOR_TEST 4` con lo stack `1`, `-2`, `0`
- **THEN** l'esecuzione prosegue dalla posizione della `LABEL 4`

### Requirement: Esecuzione del p-code FOR_NEXT

L'interprete SHALL eseguire `FOR_NEXT`, il cui operando stringa è il nome della variabile, sommando
alla variabile il passo che sta in cima allo stack e assegnando il risultato alla variabile con le
stesse regole di `STORE`. Lo stack SHALL restare invariato. Un valore della variabile non `int`
SHALL sollevare un errore.

#### Scenario: Incremento

- **WHEN** viene eseguito `FOR_NEXT i` con `i` uguale a `3` e lo stack `10`, `2`
- **THEN** `i` vale `5` e lo stack contiene ancora `10`, `2`

### Requirement: I p-code del for non sono p-code non implementati

L'interprete SHALL riconoscere `FOR_TO`, `FOR_DOWNTO`, `FOR_TEST` e `FOR_NEXT` nella fabbrica dei
p-code: l'esecuzione di un `.pcd` che li contiene non SHALL terminare con l'errore
`pcode not implemented`.

#### Scenario: Programma cpl2 con for

- **WHEN** viene eseguito un `.pcd` compilato da un sorgente che contiene un `for`
- **THEN** il programma si esegue senza l'errore `pcode not implemented`

### Requirement: Rappresentazione leggibile dei p-code del for

I p-code SHALL avere i nomi testuali `FOR_TO`, `FOR_DOWNTO`, `FOR_TEST` e `FOR_NEXT`, così che
`./cpl2-asm` li mostri con il loro operando e la conversione inversa del listato li riconosca.

#### Scenario: Listato di asm

- **WHEN** `./cpl2-asm` legge un `.pcd` compilato da `for i:=1 to 3 ... end`
- **THEN** il listato contiene le righe `FOR_TO i`, `FOR_TEST <n>` e `FOR_NEXT i`

### Requirement: Esecuzione del p-code FOREACH_INIT
L'interprete SHALL eseguire `FOREACH_INIT`, senza operando (o con `0`), sostituendo la collezione
in cima allo stack con un iteratore posizionato prima del primo elemento: la profondità dello stack
non cambia. Una collezione che non è array, dizionario o tupla SHALL sollevare un errore.

#### Scenario: Inizializzazione su un array

- **WHEN** viene eseguito `FOREACH_INIT` con l'array `[1,2]` in cima allo stack
- **THEN** in cima allo stack c'è un iteratore su quell'array e la profondità è invariata

#### Scenario: Valore non iterabile

- **WHEN** viene eseguito `FOREACH_INIT` con `nil` in cima allo stack
- **THEN** viene sollevato un errore

#### Scenario: Iteratore parallelo

- **WHEN** viene eseguito `FOREACH_INIT 2` con lo stack `[..., [1,2], ["a","b"]]`
- **THEN** lo stack diventa `[..., <iteratore>]`: un solo iteratore su entrambe le collezioni e la
  profondità diminuita di 1

#### Scenario: Iteratore parallelo su un valore non iterabile

- **WHEN** viene eseguito `FOREACH_INIT 2` con lo stack `[..., [1], 5]`
- **THEN** viene sollevato l'errore del `for each` su un valore non iterabile

### Requirement: FOREACH_INIT 2 crea un iteratore parallelo
Con l'operando `2` `FOREACH_INIT` SHALL sostituire le due collezioni in cima allo stack (la prima
sotto, la seconda in cima) con un unico iteratore parallelo su entrambe: la profondità diminuisce
di 1, ognuna delle due SHALL essere array, dizionario o tupla, e l'iteratore SHALL ammettere
`FOREACH_KEY` anche quando una delle due è una tupla.

#### Scenario: iteratore parallelo su un dizionario e un array
- **WHEN** viene eseguito `FOREACH_INIT 2` con lo stack `[..., {a:1}, [5]]`
- **THEN** lo stack diventa `[..., <iteratore>]` e la profondità è diminuita di 1

#### Scenario: chiave ammessa con una tupla
- **WHEN** dopo `FOREACH_INIT 2` con lo stack `[..., |1,2|, [3,4]]` viene eseguito `FOREACH_KEY k`
- **THEN** non viene sollevato alcun errore e `k` è registrata come chiave dell'iteratore

#### Scenario: prima collezione non iterabile
- **WHEN** viene eseguito `FOREACH_INIT 2` con lo stack `[..., 5, [1]]`
- **THEN** viene sollevato l'errore del `for each` su un valore non iterabile

### Requirement: Esecuzione dei p-code FOREACH_VAR e FOREACH_KEY

L'interprete SHALL eseguire `FOREACH_VAR` e `FOREACH_KEY`, il cui operando stringa è un nome, con
un iteratore in cima allo stack: SHALL registrare il nome come destinazione del valore
(`FOREACH_VAR`) o della chiave (`FOREACH_KEY`) e lasciare lo stack invariato, senza assegnare
nulla.

#### Scenario: Registrazione delle variabili

- **WHEN** vengono eseguiti `FOREACH_VAR i` e `FOREACH_KEY k` con `i` e `k` dichiarate nel contesto
  corrente e un iteratore su array in cima allo stack
- **THEN** lo stack è invariato e `i` e `k` conservano il valore che avevano

### Requirement: Controlli di FOREACH_VAR e FOREACH_KEY

`FOREACH_VAR` e `FOREACH_KEY` SHALL sollevare un errore il cui messaggio contiene il nome quando il
nome non è dichiarato nel contesto corrente (anche se visibile da un livello superiore).
`FOREACH_KEY` SHALL sollevare un errore anche quando l'iteratore scorre una tupla.

#### Scenario: Nome non locale

- **WHEN** viene eseguito `FOREACH_VAR i` in un contesto che non dichiara `i`, mentre il suo
  livello superiore la dichiara
- **THEN** viene sollevato un errore il cui messaggio contiene `i`

#### Scenario: Chiave su una tupla

- **WHEN** viene eseguito `FOREACH_KEY k` con `k` locale e un iteratore su tupla in cima allo stack
- **THEN** viene sollevato un errore

### Requirement: Esecuzione del p-code FOREACH_NEXT
L'interprete SHALL eseguire `FOREACH_NEXT`, il cui operando intero è una label, con un iteratore in
cima allo stack: se non restano elementi SHALL saltare alla label; altrimenti SHALL avanzare
all'elemento successivo e assegnarne valore e chiave alle variabili registrate, con le regole di
`STORE`. Lo stack SHALL restare invariato in entrambi i casi.

#### Scenario: Elemento disponibile

- **WHEN** viene eseguito `FOREACH_NEXT 3` per la prima volta su un iteratore dell'array `[7,8]`
  con `FOREACH_VAR v` e `FOREACH_KEY k` registrati
- **THEN** `v` vale `7`, `k` vale `0`, l'esecuzione prosegue con il p-code successivo e lo stack è
  invariato

#### Scenario: Collezione esaurita

- **WHEN** viene eseguito `FOREACH_NEXT 3` su un iteratore che ha già restituito tutti gli elementi
- **THEN** l'esecuzione prosegue dalla posizione della `LABEL 3`, le variabili sono invariate e lo
  stack è invariato

#### Scenario: Passo di un iteratore parallelo

- **WHEN** viene eseguito `FOREACH_NEXT 3` per la prima volta su un iteratore parallelo di `[7,8]` e
  `["a","b"]` con `FOREACH_VAR v` e `FOREACH_KEY k` registrati
- **THEN** `v` vale `7`, `k` vale `"a"` e lo stack è invariato

#### Scenario: Iteratore parallelo con lunghezze diverse

- **WHEN** viene eseguito `FOREACH_NEXT 3` su un iteratore parallelo di `[7]` e `["a","b"]` dopo
  che ha già restituito la prima coppia
- **THEN** viene sollevato un errore di lunghezze diverse e l'esecuzione non salta alla `LABEL 3`

### Requirement: FOREACH_NEXT su un iteratore parallelo
Su un iteratore parallelo `FOREACH_NEXT` SHALL assegnare come valore l'elemento della prima
collezione e come chiave l'elemento della seconda; SHALL saltare alla label quando entrambe sono
finite e SHALL sollevare un errore di lunghezze diverse quando ne è finita una sola.

#### Scenario: entrambe finite
- **WHEN** viene eseguito `FOREACH_NEXT 3` su un iteratore parallelo di `[7]` e `["a"]` dopo che ha già restituito la prima coppia
- **THEN** l'esecuzione prosegue dalla posizione della `LABEL 3` e lo stack è invariato

#### Scenario: prima collezione più lunga
- **WHEN** viene eseguito `FOREACH_NEXT 3` su un iteratore parallelo di `[7,8]` e `["a"]` dopo che ha già restituito la prima coppia
- **THEN** viene sollevato un errore di lunghezze diverse e l'esecuzione non salta alla `LABEL 3`

### Requirement: Sicurezza GC dell'iteratore

L'iteratore SHALL rendere raggiungibile per il garbage collector la collezione che scorre
durante la marcatura, finché resta sullo stack.
L'iteratore parallelo SHALL rendere raggiungibili entrambe le collezioni.

#### Scenario: Collezione temporanea durante il ciclo

- **WHEN** un `for each` scorre un array costruito nell'espressione (`for each i in [1,2,3]`) e il
  corpo alloca abbastanza oggetti da far partire una raccolta
- **THEN** il ciclo visita tutti gli elementi dell'array senza errori

#### Scenario: Collezioni temporanee in parallelo

- **WHEN** una dict comprehension parallela scorre due array costruiti nell'espressione e il calcolo
  di chiave e valore alloca abbastanza oggetti da far partire una raccolta
- **THEN** la comprehension visita tutti gli elementi di entrambi gli array senza errori

### Requirement: I p-code del for each non sono p-code non implementati

L'interprete SHALL riconoscere `FOREACH_INIT`, `FOREACH_VAR`, `FOREACH_KEY` e `FOREACH_NEXT` nella
fabbrica dei p-code: l'esecuzione di un `.pcd` che li contiene non SHALL terminare con l'errore
`pcode not implemented`.

#### Scenario: Programma cpl2 con for each

- **WHEN** viene eseguito un `.pcd` compilato da un sorgente che contiene un `for each`
- **THEN** il programma si esegue senza l'errore `pcode not implemented`

### Requirement: Rappresentazione leggibile dei p-code del for each

I p-code SHALL avere i nomi testuali `FOREACH_INIT`, `FOREACH_VAR`, `FOREACH_KEY` e
`FOREACH_NEXT`, così che `./cpl2-asm` li mostri con il loro operando e la conversione inversa del
listato li riconosca.

#### Scenario: Listato di asm

- **WHEN** `./cpl2-asm` legge un `.pcd` compilato da `for each v,k in a ... end`
- **THEN** il listato contiene le righe `FOREACH_INIT`, `FOREACH_VAR v`, `FOREACH_KEY k` e
  `FOREACH_NEXT <n>`

### Requirement: Esecuzione del p-code COMPR_APPEND
L'interprete SHALL eseguire `COMPR_APPEND`, senza operando, con lo stack che contiene in cima un
valore, sotto di esso un iteratore e sotto ancora un array: SHALL aggiungere il valore in fondo a
quell'array e toglierlo dallo stack, lasciando array e iteratore al loro posto.

#### Scenario: Aggiunta di un elemento

- **WHEN** viene eseguito `COMPR_APPEND` con lo stack `[..., [1], <iteratore>, 2]`
- **THEN** lo stack diventa `[..., [1,2], <iteratore>]`: la profondità diminuisce di 1 e l'array è
  lo stesso oggetto di prima, con un elemento in più

#### Scenario: Inserimento di una coppia

- **WHEN** viene eseguito `COMPR_APPEND 2` con lo stack `[..., {}, <iteratore>, 0, 7]`
- **THEN** lo stack diventa `[..., {0:7}, <iteratore>]`: la profondità diminuisce di 2 e il
  dizionario è lo stesso oggetto di prima

#### Scenario: Chiave già presente

- **WHEN** viene eseguito `COMPR_APPEND 2` con lo stack `[..., {a:1}, <iteratore>, "a", 2]`
- **THEN** il dizionario diventa `{a:2}`

### Requirement: COMPR_APPEND 2 inserisce una coppia nel dizionario
Con l'operando `2` lo stack SHALL contenere in cima un valore, sotto una chiave, sotto un
iteratore e sotto ancora un dizionario: `COMPR_APPEND 2` SHALL inserire nel dizionario la coppia,
con la chiave convertita in stringa come nella costante dizionario e l'eventuale valore
precedente sostituito, e togliere chiave e valore dallo stack.

#### Scenario: chiave non stringa
- **WHEN** viene eseguito `COMPR_APPEND 2` con lo stack `[..., {}, <iteratore>, 1, "x"]`
- **THEN** il dizionario ha la chiave `"1"` con valore `"x"`, come in `{1:"x"}`, e la profondità diminuisce di 2

#### Scenario: due chiavi diverse
- **WHEN** viene eseguito `COMPR_APPEND 2` due volte, con le coppie `"a", 1` e `"b", 2`
- **THEN** il dizionario contiene entrambe le coppie

### Requirement: COMPR_APPEND riconosciuto da interprete e asm

L'interprete SHALL riconoscere `COMPR_APPEND` nella fabbrica dei p-code (l'esecuzione non termina
con `pcode not implemented`) e `./cpl2-asm` SHALL mostrarlo con il suo nome nel listato, con l'operando quando c'è.

#### Scenario: Listato di asm

- **WHEN** `./cpl2-asm` legge un `.pcd` compilato da `? [x for each x in [1,2]]`
- **THEN** il listato contiene la riga `COMPR_APPEND`

#### Scenario: Listato di asm di una dict comprehension

- **WHEN** `./cpl2-asm` legge un `.pcd` compilato da `? {k:x for each x,k in [1,2]}`
- **THEN** il listato contiene la riga `COMPR_APPEND 2`

### Requirement: Esecuzione del p-code IS

L'interprete SHALL eseguire il p-code `IS`, p-code senza operando. Lo stack di esecuzione contiene
in cima un oggetto tipo e sotto di esso un valore; il p-code li consuma entrambi e lascia al loro
posto un unico booleano, `true` se il valore appartiene al tipo secondo le regole della capability
`is-operator`, `false` altrimenti.

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `IS` con un valore e un tipo in cima allo stack di esecuzione
- **THEN** la profondità dello stack diminuisce di 1 e in cima c'è un booleano

#### Scenario: Valore conforme

- **WHEN** viene eseguita la sequenza `INT_CONST 1`, `INT_TYPE`, `IS`
- **THEN** in cima allo stack c'è `true`

#### Scenario: Operando di tipo non riconosciuto

- **WHEN** viene eseguita la sequenza `INT_CONST 1`, `INT_CONST 3`, `IS`
- **THEN** l'esecuzione termina con un errore a runtime

### Requirement: IS non è più un p-code non implementato

L'interprete SHALL riconoscere `IS` nella fabbrica dei p-code: l'esecuzione di un `.pcd` che
contiene `IS` non SHALL terminare con l'errore `pcode not implemented`.

#### Scenario: Programma con is

- **WHEN** viene eseguito il `.pcd` compilato da `? (1 is int)`
- **THEN** l'output è `true` e non compare `pcode not implemented`

### Requirement: Esecuzione del p-code DATE_TYPE

L'interprete SHALL eseguire il p-code `DATE_TYPE`, p-code senza operando, spingendo in cima allo
stack di esecuzione l'oggetto tipo che rappresenta il tipo `date`. La profondita' dello stack
SHALL aumentare di 1.

#### Scenario: Tipo date

- **WHEN** viene eseguito `DATE_TYPE`
- **THEN** lo stack di esecuzione contiene in cima l'oggetto tipo `date`

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `DATE_TYPE` su uno stack di esecuzione a una certa profondita'
- **THEN** la profondita' aumenta di 1 e in cima c'e' il tipo `date`

#### Scenario: Il tipo stampa il suo nome

- **WHEN** viene stampato l'oggetto tipo prodotto da `DATE_TYPE`
- **THEN** la rappresentazione testuale e' `date`

### Requirement: Esecuzione del p-code DATE_CONST

L'interprete SHALL eseguire il p-code `DATE_CONST`, il cui operando e' la data come otto cifre
`YYYYMMDD` cosi' come la scrive il compilatore, spingendo in cima allo stack di esecuzione un
valore data con quell'anno, mese e giorno. La profondita' dello stack SHALL aumentare di 1.

#### Scenario: Costante data

- **WHEN** viene eseguito `? #20261011#`
- **THEN** l'output e' `2026-10-11`

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `DATE_CONST 20261011` con lo stack a una certa profondita'
- **THEN** la profondita' aumenta di 1 e in cima c'e' la data `2026-10-11`

### Requirement: DATE_CONST e' condivisa e valida al caricamento

Il valore di `DATE_CONST` SHALL essere costruito una volta sola al caricamento del p-code e
condiviso a ogni esecuzione dell'istruzione; nessuna operazione SHALL modificarlo.

#### Scenario: La costante non viene modificata

- **WHEN** lo stesso p-code `DATE_CONST 20261011` viene eseguito piu' volte e il valore e'
  confrontato o assegnato a una variabile
- **THEN** ogni esecuzione produce lo stesso valore `2026-10-11`

### Requirement: Una costante di data non valida ferma il caricamento
Un operando di `DATE_CONST` che non e' una data di calendario valida SHALL far fallire il
caricamento del p-code, senza eseguire il programma: su stderr compare `<modulo>: invalid date:
#<operando>` (senza riga) e il codice di uscita e' 1; per un modulo importato segue l'errore `import
failed` dell'`import`. Lo stesso vale per `TIME_CONST` (`invalid time`) e `DATETIME_CONST` (`invalid
date and time`).

#### Scenario: Operando non valido in un p-code scritto a mano

- **WHEN** un `.pcd` scritto a mano `bad.pcd` contiene `INT_CONST 1`, `PRINT 1` e poi
  `DATE_CONST 20261301`
- **THEN** su stderr compare `bad: invalid date: #20261301`, lo stdout e' vuoto (il programma non
  parte) e il codice di uscita e' 1

#### Scenario: Modulo importato con un operando non valido

- **WHEN** il programma `im` esegue alla riga 1 `import modd` e `modd.pcd` contiene
  `DATE_CONST 20261301`
- **THEN** su stderr compaiono `modd: invalid date: #20261301` e `im:1: import failed: modd`, e il
  codice di uscita e' 1

### Requirement: DATE_TYPE e DATE_CONST non sono piu' p-code non implementati

L'interprete SHALL riconoscere `DATE_TYPE` e `DATE_CONST` nella fabbrica dei p-code:
l'esecuzione di un `.pcd` che li contiene non SHALL terminare con l'errore
`pcode not implemented`.

#### Scenario: Programma con una costante data

- **WHEN** viene eseguito il `.pcd` compilato da `var date d := #20261011#` seguito da `? d`
- **THEN** l'esecuzione termina con exit 0 e l'output e' `2026-10-11`

### Requirement: Rappresentazione leggibile dei p-code della data

`cpl2-asm` SHALL rappresentare `DATE_TYPE` senza operando e `DATE_CONST` con l'operando di otto
cifre, cosi' come sono nel `.pcd`.

#### Scenario: Listing di un programma con una data

- **WHEN** si legge con `./cpl2-asm` il p-code compilato da `var date d := #20261011#`
- **THEN** il listing contiene `DATE_TYPE` e `DATE_CONST 20261011`

### Requirement: Esecuzione del p-code FLOAT_TYPE

L'interprete SHALL eseguire il p-code `FLOAT_TYPE`, p-code senza operando, spingendo in cima allo
stack di esecuzione l'oggetto tipo che rappresenta il tipo float, la cui rappresentazione testuale
è `float`.

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `FLOAT_TYPE` con lo stack di esecuzione a una certa profondità
- **THEN** la profondità dello stack aumenta di 1 e il tipo float risiede in cima

#### Scenario: Dichiarazione di una variabile float

- **WHEN** viene eseguito `var float x` seguito da `? (x is float)`
- **THEN** la dichiarazione non termina con `pcode not implemented` e l'output è `false` (`x` vale `nil`)

### Requirement: FLOAT_TYPE non è più un p-code non implementato

L'interprete SHALL riconoscere `FLOAT_TYPE` nella fabbrica dei p-code: l'esecuzione di un `.pcd` che
contiene `FLOAT_TYPE` non SHALL terminare con l'errore `pcode not implemented`.

#### Scenario: Programma con il tipo float

- **WHEN** viene eseguito il `.pcd` compilato da `? (1 is float)`
- **THEN** l'output è `false` e non compare `pcode not implemented`

### Requirement: Esecuzione del p-code FLOAT_CONST

L'interprete SHALL eseguire il p-code `FLOAT_CONST`, il cui operando è il testo della costante
così come lo scrive il compilatore, spingendo in cima allo stack di esecuzione un valore float con
quel valore numerico (precisione doppia). La profondità dello stack SHALL aumentare di 1.

#### Scenario: Stampa di una costante float

- **WHEN** viene eseguito il programma `? 3.14`
- **THEN** l'output è `3.14`

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `FLOAT_CONST 2.5` con lo stack di esecuzione a una certa profondità
- **THEN** la profondità dello stack aumenta di 1 e in cima c'è il float `2.5`

#### Scenario: Costante con separatori di cifre

- **WHEN** viene eseguito il programma `? 1_000.25`
- **THEN** l'output è `1000.25`

#### Scenario: Il valore è un float

- **WHEN** viene eseguito il programma `? (3.14 is float)` seguito da `? (3.14 is int)`
- **THEN** l'output è `true` seguito da `false`

#### Scenario: Assegnazione a una variabile float con il controllo di tipo attivo

- **WHEN** viene eseguito con `--typecheck` il programma `var float x := 0.5` seguito da `? x`
- **THEN** l'assegnazione è accettata e l'output è `0.5`

### Requirement: Rappresentazione stampabile del valore float

La rappresentazione testuale di un valore float SHALL essere la forma decimale più corta che,
riletta, dà esattamente lo stesso valore, e SHALL sempre distinguersi da un intero: quando quella
forma non contiene né il punto decimale né un esponente, SHALL esserle aggiunto `.0`.

#### Scenario: Nessuno zero finale superfluo

- **WHEN** viene eseguito il programma `? 3.140`
- **THEN** l'output è `3.14`

#### Scenario: Float con valore intero

- **WHEN** viene eseguito il programma `? 2.0` seguito da `? 7.`
- **THEN** l'output è `2.0` seguito da `7.0`

#### Scenario: Valore non rappresentabile esattamente

- **WHEN** viene eseguito il programma `? 0.1`
- **THEN** l'output è `0.1`

### Requirement: FLOAT_CONST non è più un p-code non implementato

L'interprete SHALL riconoscere `FLOAT_CONST` nella fabbrica dei p-code: l'esecuzione di un `.pcd`
che contiene `FLOAT_CONST` non SHALL terminare con l'errore `pcode not implemented`.

#### Scenario: Programma con una costante float

- **WHEN** viene eseguito il `.pcd` compilato da `? 1.5`
- **THEN** l'esecuzione termina con exit 0 e l'output è `1.5`

### Requirement: La costante float non viene modificata dall'esecuzione

Il valore prodotto da `FLOAT_CONST` SHALL restare lo stesso a ogni esecuzione dello stesso p-code,
anche quando il valore è stato usato come operando di un'operazione o assegnato a una variabile.

#### Scenario: Costante rieseguita in un ciclo

- **WHEN** un ciclo esegue tre volte `? -1.5` seguito da `? 1.5`
- **THEN** l'output è `-1.5` seguito da `1.5` per tutte e tre le iterazioni

### Requirement: Esecuzione del p-code UMINUS sui float

L'interprete SHALL eseguire `UMINUS` anche quando in cima allo stack c'è un float, sostituendolo
con un nuovo float di valore opposto e lasciando invariato il float da cui parte. La profondità
dello stack SHALL restare invariata.

#### Scenario: Negazione di una costante float

- **WHEN** viene eseguito il programma `? -2.5`
- **THEN** l'output è `-2.5`

#### Scenario: Doppia negazione

- **WHEN** viene eseguito il programma `? - -0.75`
- **THEN** l'output è `0.75`

#### Scenario: Variabile float non modificata

- **WHEN** viene eseguito il programma `var float f:=4.5` seguito da `? -f` e poi da `? f`
- **THEN** l'output è `-4.5` seguito da `4.5`

#### Scenario: Il risultato è ancora un float

- **WHEN** viene eseguito il programma `? (-2.5 is float)`
- **THEN** l'output è `true`

### Requirement: Aritmetica fra float

L'interprete SHALL eseguire `PLUS`, `MINUS`, `MULT` e `FDIV` quando entrambi gli operandi sono
float, sostituendo i due operandi in cima allo stack con un nuovo float che vale la somma, la
differenza, il prodotto o il quoziente in precisione doppia. La profondità dello stack SHALL
diminuire di 1 e gli operandi SHALL restare invariati.

#### Scenario: Somma di due float

- **WHEN** viene eseguito il programma `? 1.5 + 1.5`
- **THEN** l'output è `3.0`

#### Scenario: Differenza, prodotto e quoziente

- **WHEN** viene eseguito il programma `? 2.5 - 0.5` seguito da `? 1.5 * 2.0` e da `? 1.0 / 4.0`
- **THEN** l'output è `2.0` seguito da `3.0` e da `0.25`

#### Scenario: Risultato in precisione doppia

- **WHEN** viene eseguito il programma `? 0.1 + 0.2`
- **THEN** l'output è `0.30000000000000004`

#### Scenario: Il risultato è un float

- **WHEN** viene eseguito il programma `? (1.5 + 1.5 is float)`
- **THEN** l'output è `true`

#### Scenario: Gli operandi non cambiano

- **WHEN** viene eseguito il programma `var float a:=1.5` seguito da `? a + a`, `? a * a` e `? a`
- **THEN** l'output è `3.0` seguito da `2.25` e da `1.5`

#### Scenario: La costante non cambia fra un giro e l'altro

- **WHEN** un ciclo esegue tre volte `? 0.5 + 0.25`
- **THEN** l'output è `0.75` per tutte e tre le iterazioni

### Requirement: Divisione float per zero

La divisione con almeno un operando float e divisore zero SHALL seguire IEEE 754 senza errore di
runtime: un dividendo non nullo dà un infinito col segno del risultato (stampato `inf` o `-inf`),
zero diviso zero dà un NaN (stampato `nan` o `-nan`).

#### Scenario: Divisione per zero positiva e negativa

- **WHEN** viene eseguito il programma `? 1.0 / 0.0` seguito da `? -1.0 / 0.0`
- **THEN** l'output è `inf` seguito da `-inf` e il programma termina normalmente

#### Scenario: Zero diviso zero

- **WHEN** viene eseguito il programma `var float z := 0.0 / 0.0` seguito da `? (z = z)` e da
  `? (z <> z)`
- **THEN** l'output è `false` seguito da `true`

### Requirement: Confronti fra float

L'interprete SHALL eseguire `EQ`, `LT`, `LE`, `GE`, `GT` e `NE` quando entrambi gli operandi sono
float, sostituendo i due operandi in cima allo stack con `true` o `false` secondo il confronto
numerico in precisione doppia. La profondità dello stack SHALL diminuire di 1.

#### Scenario: Minore e maggiore

- **WHEN** viene eseguito il programma `? 1.5 < 2.5` seguito da `? 1.5 > 2.5`
- **THEN** l'output è `true` seguito da `false`

#### Scenario: Confronti con valori uguali

- **WHEN** viene eseguito il programma `? 2.5 <= 2.5`, `? 2.5 >= 2.5`, `? 2.5 = 2.5` e
  `? 2.5 <> 2.5`
- **THEN** l'output è `true`, `true`, `true` e `false`

#### Scenario: Confronto in un ciclo

- **WHEN** viene eseguito il programma `var float x := 0.0` seguito da `while x < 1.0` con corpo
  `x := x + 0.25` e poi `? x`
- **THEN** l'output è `1.0`

### Requirement: Promozione a float negli operandi misti

Quando uno degli operandi di `PLUS`, `MINUS`, `MULT`, `FDIV`, `EQ`, `LT`, `LE`, `GE`, `GT` o `NE`
è un float e l'altro è un intero, in qualunque ordine, l'intero SHALL essere convertito in float
e l'operazione SHALL essere eseguita come fra due float: l'aritmetica produce un float, i
confronti `true`/`false`.

#### Scenario: Intero a sinistra e a destra

- **WHEN** viene eseguito il programma `? 1 + 0.5` seguito da `? 0.5 + 1`
- **THEN** l'output è `1.5` seguito da `1.5`

#### Scenario: Il risultato misto è un float anche quando è intero

- **WHEN** viene eseguito il programma `? 2 * 1.5` seguito da `? (2 * 1.5 is float)`
- **THEN** l'output è `3.0` seguito da `true`

#### Scenario: Divisione mista

- **WHEN** viene eseguito il programma `? 1 / 2.0` seguito da `? 3.0 / 2`
- **THEN** l'output è `0.5` seguito da `1.5`

#### Scenario: Confronti misti

- **WHEN** viene eseguito il programma `? 1 < 1.5`, `? 2.5 > 3`, `? 1 = 1.0` e `? 1.0 <> 1`
- **THEN** l'output è `true`, `false`, `true` e `false`

### Requirement: Le operazioni fra interi non cambiano

Quando entrambi gli operandi sono interi, `PLUS`, `MINUS`, `MULT`, `MOD` e `IDIV` SHALL produrre un intero.

#### Scenario: Divisione fra interi

- **WHEN** viene eseguito il programma `? 7 div 2` seguito da `? (7 div 2 is int)`
- **THEN** l'output è `3` seguito da `true`

#### Scenario: Somma fra interi

- **WHEN** viene eseguito il programma `? 1 + 2` seguito da `? (1 + 2 is float)`
- **THEN** l'output è `3` seguito da `false`

### Requirement: Float con un operando non numerico

L'esecuzione di `PLUS`, `MINUS`, `MULT`, `FDIV`, `EQ`, `LT`, `LE`, `GE`, `GT` o `NE` con un
operando float e l'altro che non è né un intero né un float (stringa, bool, nil, array, dict,
tuple, tipo, procedura, modulo) SHALL interrompere il programma con un errore di runtime, senza
produrre un valore. Fa eccezione `nil` come operando di `EQ` o `NE`: il confronto con `nil` è
sempre definito e vale `false` per `=` e `true` per `<>`.

#### Scenario: Float più stringa

- **WHEN** viene eseguito il programma `? 1.5 + 'a'`
- **THEN** l'esecuzione termina con un errore di runtime e non stampa alcun valore per quella
  riga

#### Scenario: Stringa confrontata con un float

- **WHEN** viene eseguito il programma `? 'a' < 1.5`
- **THEN** l'esecuzione termina con un errore di runtime e non stampa alcun valore per quella
  riga

#### Scenario: Float uguale a nil

- **WHEN** viene eseguito il programma `? 1.5 = nil` seguito da `? 1.5 <> nil`
- **THEN** l'output è `false` seguito da `true`, senza errori

#### Scenario: Float minore di nil

- **WHEN** viene eseguito il programma `? 1.5 < nil`
- **THEN** l'esecuzione termina con l'errore `the right operand of < is nil` e non stampa alcun
  valore per quella riga

### Requirement: Esecuzione del p-code WITH_TYPE

L'interprete SHALL eseguire il p-code `WITH_TYPE`, che riceve il tipo base in cima allo stack di
esecuzione. SHALL costruire un oggetto tipo con `with` che tiene il tipo base e l'intervallo di
p-code del predicato, lo SHALL lasciare al posto del tipo base, e SHALL saltare il predicato
portando il program counter oltre l'`ENDWITH` corrispondente. L'inizio dell'intervallo SHALL
essere l'istruzione subito dopo `WITH_TYPE`.

#### Scenario: Costruzione del tipo con with

- **WHEN** viene eseguito `INT_TYPE` seguito da `WITH_TYPE` e dal predicato `LOAD this`, `INT_CONST 0`, `GT`, `ENDWITH` quando lo stack contiene il tipo `int`
- **THEN** in cima allo stack resta un unico oggetto tipo con `with`, con tipo base `int`, e il predicato non viene eseguito

#### Scenario: Salto del predicato

- **WHEN** viene eseguito `WITH_TYPE` con un predicato che stampa e le istruzioni successive all'`ENDWITH` continuano il programma
- **THEN** il predicato non stampa niente e l'esecuzione riprende dall'istruzione dopo `ENDWITH`

### Requirement: WITH_TYPE trova l'ENDWITH anche annidato

La ricerca dell'`ENDWITH` da parte di `WITH_TYPE` SHALL tenere conto dei `WITH_TYPE` annidati
dentro il predicato, fermandosi solo all'`ENDWITH` che chiude il `WITH_TYPE` corrente. Se
l'`ENDWITH` non esiste, l'esecuzione SHALL fermarsi con un errore a runtime.

#### Scenario: WITH_TYPE annidato

- **WHEN** il predicato contiene a sua volta un `WITH_TYPE` ... `ENDWITH`
- **THEN** il primo `WITH_TYPE` si ferma al proprio `ENDWITH`, non a quello annidato

#### Scenario: ENDWITH mancante

- **WHEN** viene eseguito un `WITH_TYPE` senza un `ENDWITH` corrispondente nel programma
- **THEN** l'esecuzione fallisce con un errore a runtime che nomina `WITH_TYPE` e `ENDWITH`

### Requirement: Esecuzione del p-code ENDWITH

L'interprete SHALL eseguire il p-code `ENDWITH` fermando la valutazione in corso, senza toccare lo
stack di esecuzione: il valore del predicato resta in cima. `ENDWITH` viene raggiunto solo
durante la valutazione di un predicato; durante l'esecuzione normale il `WITH_TYPE` lo salta.

#### Scenario: Fine del predicato

- **WHEN** la valutazione di un predicato raggiunge `ENDWITH`
- **THEN** l'esecuzione si ferma, lo stack non cambia e il valore del predicato resta in cima

### Requirement: WITH_TYPE e ENDWITH nella rappresentazione leggibile

`cpl2-asm` SHALL riconoscere i p-code `WITH_TYPE` e `ENDWITH` e SHALL stamparli con quei nomi nella
rappresentazione leggibile del p-code; la conversione inversa SHALL li ritradurre negli stessi
codici.

#### Scenario: Elenco leggibile

- **WHEN** un programma contiene un tipo con `with` compilato e lo si passa ad `cpl2-asm`
- **THEN** l'elenco mostra `WITH_TYPE` e `ENDWITH` sui rispettivi p-code

### Requirement: Divisione intera per zero

Quando entrambi gli operandi sono interi e il divisore e' `0`, `FDIV` (`/`), `IDIV` (`div`) e
`MOD` (`mod`) SHALL interrompere il programma con l'errore runtime `integer division by zero`,
riportato su stderr come `<modulo>:<riga>: integer division by zero` con codice di uscita 1.
Con un operando float la divisione SHALL restare quella IEEE.

#### Scenario: barra fra interi
- **WHEN** il programma `p` esegue `? 1` e alla riga 2 `? 1 / 0`
- **THEN** l'output e' `1`, su stderr compare `p:2: integer division by zero` e il codice di uscita e' 1

#### Scenario: div e mod
- **WHEN** il programma esegue `var int z := 0` e poi `? 7 div z`, oppure `? 7 mod z`
- **THEN** l'esecuzione fallisce con `integer division by zero`

#### Scenario: divisore float
- **WHEN** il programma esegue `? 1 / 0.0`
- **THEN** stampa `inf` senza errori

### Requirement: Overflow della divisione intera

`INT_MIN div -1` SHALL interrompere il programma con l'errore runtime
`integer overflow` (il quoziente `9223372036854775808` non sta in un `int`); `INT_MIN mod -1`
SHALL dare `0`, il resto matematico, senza errore, e `INT_MIN / -1` un `float`.

#### Scenario: INT_MIN diviso -1
- **WHEN** il programma esegue `var int m := -9223372036854775807 - 1` e poi `? m / -1`, `? m div -1` in un `try` e `? m mod -1`
- **THEN** la prima stampa `9223372036854775808.0`, il `catch` riceve `integer overflow` e l'ultima stampa `0`

### Requirement: La barra fra interi da' un float
`a / b` SHALL compilarsi in `FDIV`, che fra due `int` da' il quoziente reale come `float`, anche quando e' intero, e con gli altri operandi converte l'eventuale `int` in `float`.

#### Scenario: quoziente
- **WHEN** si esegue `? 7 / 2, " ", 6 / 2, " ", 7 div 2`
- **THEN** stampa `3.5 3.0 3`

#### Scenario: assegnato a un int
- **WHEN** si esegue con `-c` `var int x := 7 / 2`
- **THEN** e' l'errore `x: value 3.5 is not compatible with type int`

### Requirement: MOD con un float
`MOD` con almeno un operando `float` e l'altro numero SHALL dare un `float`: il resto della divisione troncata verso zero, con il segno del primo operando. Con divisore zero SHALL seguire IEEE e dare un `nan`.

#### Scenario: resti
- **WHEN** si esegue `? 7.5 mod 2, " ", -7.5 mod 2, " ", 7 mod 2.5`
- **THEN** stampa `1.5 -1.5 2.0`

#### Scenario: operando non numerico
- **WHEN** si esegue `? 7.5 mod "a"`
- **THEN** l'esecuzione termina con un errore di runtime

### Requirement: IDIV resta un'operazione intera
`IDIV` con almeno un operando `float` SHALL interrompere il programma con un errore di runtime.

#### Scenario: Divisione intera con un float a destra
- **WHEN** viene eseguito il programma `? 5 div 2.0`
- **THEN** l'esecuzione termina con un errore di runtime e non stampa alcun valore per quella riga

### Requirement: Un codice libero non si carica
Un `.pcd` che contiene un codice non assegnato a nessun pcode SHALL NOT essere eseguito: l'interprete SHALL scrivere su stderr `<file>: unknown pcode <n>: recompile the source` e terminare con codice 1; `verify` SHALL rifiutarlo.

#### Scenario: la vecchia divisione
- **WHEN** si esegue un `.pcd` di prima della change divisione-float, che contiene il codice 4
- **THEN** su stderr compare `unknown pcode 4: recompile the source` e non si esegue niente
