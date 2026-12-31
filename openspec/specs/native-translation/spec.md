# native-translation Specification

## Purpose
Le func e proc `native auto`: il compilatore ricava dal corpo cpl2 il corpo C++ della libreria nativa. Definisce quali
corpi si traducono, le garanzie di uguaglianza con cpl2 eseguito con `--typecheck` e che cosa succede quando la libreria
non è aggiornata.

## Requirements

### Requirement: native auto
Una func, proc o metodo, anche generico, la cui firma finisce con `native auto` SHALL avere il corpo cpl2 sotto la firma, chiuso
da `end`; con `native auto ...` SHALL averlo in `... func <nome>` o `... proc <nome>`. Per il resto SHALL
comportarsi come con `native ...`: stessi controlli, corpo cpl2 se la libreria manca.
`auto` SHALL restare un nome utilizzabile.

#### Scenario: senza libreria
- **WHEN** `numeri.cpl` dichiara `fib` con `native auto` e il suo corpo, non c'è `numeri.so` e si esegue `? numeri.fib(30)`
- **THEN** stampa `832040` e niente su stderr

#### Scenario: auto come nome
- **WHEN** un sorgente contiene `var int auto := 3` e `? auto`
- **THEN** si compila e stampa `3`

#### Scenario: un metodo
- **WHEN** `lista.cpl` contiene `class pesante(nodo)` con `func int doppio() native auto`, si esegue `cpl2-comp --build lista.cpl` e si chiama `doppio()` su un `pesante` con `peso` 5
- **THEN** il risultato è `10` e il corpo eseguito è quello C++

### Requirement: Corpi generati
`cpl2-comp --native <x>.cpl` SHALL scrivere in `<x>_native.cpp` il corpo C++ di ogni func e proc `native auto`. Se
tutte le func e proc `native` del modulo sono `native auto`, la libreria SHALL potersi compilare dal solo
`<x>_native.cpp`.

#### Scenario: nessun file scritto a mano
- **WHEN** si esegue `cpl2-comp --native numeri.cpl`, si compila `numeri_native.cpp` in `numeri.so` e si esegue `uso.cpl`
- **THEN** l'uscita è uguale a `uso.out`

### Requirement: Stessi risultati di cpl2
Il corpo tradotto SHALL dare lo stesso valore del corpo cpl2 eseguito con `--typecheck`, compresa l'ultima cifra
dei `float`. Il file generato SHALL NOT compilarsi con opzioni che cambiano il calcolo dei `float`, come
`-ffast-math`.

#### Scenario: float
- **WHEN** una func `native auto` esegue `result := result * 0.1 + i / 3.0` in un ciclo da 19 a 1
- **THEN** con e senza libreria stampa `0.411522633744856`

### Requirement: Stessi errori di cpl2
Un errore in un corpo tradotto SHALL avere messaggio, modulo, riga e valore uguali a quelli del corpo cpl2
eseguito con `--typecheck`: trabocco, divisione per zero, `nil` in un'operazione o in un tipo con `!`, `result` non
assegnato, `assert`, contratti e `raise`. Le righe sono quelle del sorgente da cui la libreria è stata compilata.

#### Scenario: trabocco
- **WHEN** `numeri.fattoriale(25)` trabocca alla riga 45 di `numeri.cpl`
- **THEN** l'errore è `numeri:45: integer overflow`

#### Scenario: il valore di raise
- **WHEN** il corpo esegue `raise("voto negativo")` e chi chiama ha `catch (str s)`
- **THEN** il `catch` prende l'errore e `s` vale `voto negativo`

#### Scenario: un errore preso
- **WHEN** un corpo `native auto` esegue `a / b` con `b` uguale a 0 dentro un `try` con `catch (error e)`
- **THEN** `e.Line()` e `e.Message()` sono gli stessi con e senza la libreria

### Requirement: Contratti nelle chiamate fra func tradotte
Una chiamata da un corpo tradotto a una func o proc `native` dello stesso modulo SHALL eseguire i `pre` e i `post`
di quella chiamata, come in cpl2.

#### Scenario: pre falso nella ricorsione
- **WHEN** `func int! g(int! n) n >= 0 >> native auto` ha il corpo `result := g(n - 1)` e si chiama `g(2)`
- **THEN** l'errore è `pre: n >= 0`

### Requirement: Che cosa si traduce
Ogni corpo `native auto` SHALL essere traducibile. Un costrutto senza una traduzione in C++ SHALL essere eseguito
dall'interprete, dall'interno del corpo C++: istanze, variabili del modulo e di altri moduli, generici, date, tuple, unioni,
`is`, `switch type`, `try` e chiamate di func non tradotte. Un corpo che usa solo valori semplici e i loro contenitori SHALL
continuare a non passare dall'interprete per le singole istruzioni.

#### Scenario: gli esempi
- **WHEN** si esegue `cpl2-comp --native` su `numeri.cpl`
- **THEN** esce con 0 e traduce le sei func

#### Scenario: una variabile del modulo
- **WHEN** il corpo di `a` esegue `contatore := contatore + 1`, con `contatore` una variabile del modulo, e si usa `--build`
- **THEN** la compilazione riesce e dopo due chiamate di `a` `contatore` è aumentato di 2

#### Scenario: Pow fra interi
- **WHEN** un corpo contiene `math.Pow(2, n)` con `n` di tipo `int!`
- **THEN** si traduce, e con e senza la libreria il risultato è un `int` per `n` uguale a 3 e un `float` per `n` uguale a -1

### Requirement: Libreria non aggiornata
Se il corpo, i contratti, le costanti usate o le func chiamate di una func `native auto` sono cambiati dopo la
compilazione della libreria, l'interprete SHALL eseguire il corpo cpl2 e scrivere su stderr la nota
`native '<f>': the cpl2 body has changed: the cpl2 body is used`. Una modifica che sposta soltanto le righe SHALL
NOT avere questo effetto.

#### Scenario: corpo cambiato
- **WHEN** si modifica il corpo di `primi`, si ricompila solo `numeri.pcd` e si esegue `numeri.primi(100)`
- **THEN** compare la nota e il risultato è quello del corpo nuovo

### Requirement: Operazioni sui contenitori
In un corpo `native auto` SHALL essere traducibili: letterali e costruttori con tipo di array e dict, anche annidati;
lettura e scrittura con uno o più indici; `for each` e comprensioni su una collezione; `Len`, `Append`, `Insert`,
`Remove`, `Has`, `Get`, `Keys`, `Clear` e `Clone`.

#### Scenario: gli esempi con i contenitori
- **WHEN** si esegue `cpl2-comp --native contenitori.cpl`, si compila `contenitori_native.cpp` in `contenitori.so` e si esegue `uso_contenitori.cpl`
- **THEN** l'uscita è uguale a `uso_contenitori.out`, come senza la libreria

### Requirement: Contenitori ricevuti
Un corpo tradotto SHALL modificare l'array o il dict di chi chiama, non una copia. Le modifiche fatte prima di un
errore SHALL restare. Una scrittura in un contenitore costante SHALL dare l'errore di cpl2.

#### Scenario: modifica sul posto
- **WHEN** `a` e `stesso` sono lo stesso array `[5,3,9,1,7]` e si chiama `contenitori.ordina(a, 0, 4)` con la libreria
- **THEN** `a` e `stesso` stampano `[1,3,5,7,9]`

#### Scenario: un errore a metà
- **WHEN** `contenitori.azzera(a, 9)` riceve un array di 5 elementi
- **THEN** l'errore è `array: index 5 out of range`, alla riga dell'assegnazione, e `a` vale `[0,0,0,0,0]`

#### Scenario: un array costante
- **WHEN** si chiama `contenitori.ordina(FISSO, 0, 1)` con `const array[int] FISSO := [2, 1]`
- **THEN** l'errore è `array: the value is constant and cannot be modified`

### Requirement: Contenitori condivisi
Due riferimenti allo stesso contenitore SHALL restare lo stesso contenitore in un corpo tradotto: fra parametri,
variabili locali, elementi di altri contenitori e risultato.

#### Scenario: due righe uguali
- **WHEN** un corpo `native auto` riceve `m`, costruita con `var array[int] r := [0, 0]` e `m := [r, r]`, ed esegue `m[0, 1] := 5`
- **THEN** con e senza la libreria `m` stampa `[[0,5],[0,5]]`

#### Scenario: il risultato è il parametro
- **WHEN** `func array[int] g(array[int] a) native auto` ha il corpo `result := a`, si esegue `var array[int] b := g(a)` e poi `b.Append(1)`
- **THEN** con e senza la libreria anche `a` ha l'elemento in più

### Requirement: Tipo degli elementi di un contenitore
Un corpo tradotto SHALL rispettare il tipo con cui il contenitore è stato creato, anche se la variabile ne dichiara
uno più ampio.

#### Scenario: nil in un array[int!]
- **WHEN** un corpo `native auto` con il parametro `array[int] a` esegue `a[0] := nil` e riceve un `array[int!]`
- **THEN** l'errore è `array[int!]: value nil is not compatible with type int!`

### Requirement: Costo di un array ricevuto
Una chiamata a una func tradotta SHALL NOT copiare per intero un array di cui il corpo usa pochi elementi.

#### Scenario: ricerca binaria
- **WHEN** si chiama 1000 volte `contenitori.cerca` su un array di un milione di elementi con la libreria
- **THEN** il tempo è dello stesso ordine di quello in cpl2 (pochi millisecondi), non di secondi

### Requirement: Ordine dei dizionari
`for each` su un dizionario e la sua stampa SHALL avere lo stesso ordine con e senza la libreria.

#### Scenario: una chiave tolta
- **WHEN** un corpo `native auto` crea `{"z": 1, "a": 2, "m": 3}`, toglie `"z"` e restituisce il dizionario
- **THEN** con e senza la libreria stampa `{m:3,a:2}`

### Requirement: Elementi con un predicato
Se un contenitore ricevuto ha elementi di un tipo con `with`, una scrittura di un corpo tradotto in quel contenitore, o
in una sua copia fatta con `Clone`, SHALL eseguire il predicato come in cpl2 con `-c`.

#### Scenario: un array di positivi
- **WHEN** un corpo `native auto` con il parametro `array[int] p` esegue `p[1] := -3` e riceve un `array[positivo]`, con `type int with this>0 positivo`
- **THEN** l'errore è `array[int with(...)]: value -3 is not compatible with type int with(...)`, con e senza la libreria

### Requirement: Str nei corpi tradotti

In un corpo `native auto` una chiamata di `Str` SHALL essere traducibile con ogni argomento di un tipo ammesso in quei
corpi (`int`, `float`, `bool`, `str`, i loro array e dizionari) e con `nil`, e SHALL dare la stessa stringa
dell'interprete, compreso l'ordine delle voci di un dizionario.

#### Scenario: valori semplici
- **WHEN** il corpo di `func str! f(int n, float! x) native auto` e' `result := Str(n) + " " + Str(x)` e si chiama
  `f(nil, 2)` con la libreria e senza
- **THEN** il risultato e' `nil 2.0` in entrambi i casi

#### Scenario: contenitori
- **WHEN** il corpo di `func str! g(array[int]! a, dict[int]! d) native auto` e' `result := Str(a) + Str(d)` e si chiama
  `g([1, nil], {"b": 1, "a": 2, "c": 3})` con la libreria e senza
- **THEN** il risultato e' lo stesso in entrambi i casi e comincia con `[1,nil]{`

### Requirement: Una classe native auto
`native auto` in fondo alla riga di `class`, dopo le basi e `<...>`, SHALL equivalere a `native auto` su ogni metodo della
classe che ha un corpo cpl2, `Init` e corpi separati compresi. SHALL NOT riguardare i metodi `abstract`, gli
inizializzatori degli attributi, le condizioni di `with`, gli invarianti e le classi derivate.

#### Scenario: gli esempi
- **WHEN** si esegue `cpl2-comp --build lista.cpl`, con `class lista native auto`, e poi `uso_lista.cpl`
- **THEN** l'uscita è uguale a `uso_lista.out`, come senza la libreria

#### Scenario: una classe derivata
- **WHEN** `class pesante(nodo)` non ha il segno, ridefinisce `somma`, e `nodo` è `native auto`
- **THEN** `somma` di `pesante` è eseguita dall'interprete e i metodi ereditati da `nodo` dalla libreria

### Requirement: Un modulo native auto
`module native auto` come prima istruzione di un sorgente SHALL equivalere a `native auto` su ogni func e proc con un corpo
cpl2 e su ogni classe del modulo. Il codice a livello di modulo e le leggi SHALL restare all'interprete. In un altro punto
SHALL essere l'errore `'module native auto' must be the first statement`; nella sessione interattiva `'module native auto'
is not allowed in the interactive session`.

#### Scenario: gli esempi
- **WHEN** si esegue `cpl2-comp --build conti.cpl`, che comincia con `module native auto`, e poi `uso_lista.cpl`
- **THEN** l'uscita è uguale a `uso_lista.out`, come senza la libreria

#### Scenario: una func scritta a mano
- **WHEN** un modulo `native auto` contiene anche `func int! f() native`
- **THEN** il corpo di `f` si scrive a mano in `<x>.cpp`, come in un modulo senza il segno

#### Scenario: non all'inizio
- **WHEN** `module native auto` viene dopo `var int x`
- **THEN** la compilazione fallisce con `'module native auto' must be the first statement`

### Requirement: Attributi nei corpi tradotti
Una lettura o scrittura di un attributo in un corpo tradotto SHALL avere lo stesso effetto che in cpl2 con `--typecheck`,
anche per attributi costanti, `local`, dentro un `with` e di classi con invarianti, e per `get_X`/`set_X`.

#### Scenario: un attributo costante
- **WHEN** un corpo `native auto` esegue `o.k := 2`, con `const int k := 1` nella classe di `o`
- **THEN** l'errore è `k: a constant cannot be assigned`, con e senza la libreria

#### Scenario: un invariante
- **WHEN** un corpo `native auto` di un'altra classe scrive in `o.n` un valore che rende falso l'invariante della classe di `o`
- **THEN** l'errore è quello dell'invariante, alla riga dell'assegnazione, con e senza la libreria

### Requirement: Metodi ridefiniti
Una chiamata di un metodo da un corpo tradotto SHALL eseguire la versione della classe dell'oggetto, anche se è
ridefinita in una classe non tradotta o di un altro modulo. Se la ridefinizione di un altro modulo ha un risultato di
tipo diverso, il corpo tradotto che usa il risultato SHALL dare un errore di tipo e SHALL NOT usare un valore sbagliato.

#### Scenario: una ridefinizione
- **WHEN** `lista.totale` è tradotto e chiama `q.somma(k)`, e un elemento della lista è un `pesante`, che ridefinisce `somma`
- **THEN** per quell'elemento si esegue `somma` di `pesante`

### Requirement: Oggetti vivi durante un corpo tradotto
Un oggetto usato da un corpo tradotto SHALL NOT essere liberato dal GC finché il corpo può ancora usarlo.

#### Scenario: molti oggetti
- **WHEN** un corpo `native auto` crea una lista di 1000 nodi, con una raccolta del GC a ogni allocazione
- **THEN** la lista ha tutti i nodi e la somma è quella di cpl2

### Requirement: Nota per i corpi eseguiti dall'interprete
Con `--native` e `--build`, una func, proc o metodo `native auto` in cui l'interprete esegue più della metà delle
istruzioni SHALL avere su stderr una nota alla sua riga, `note: native '<f>': <n> of <m> instructions run in the
interpreter`. La nota SHALL NOT contare come errore. Senza quelle opzioni SHALL NOT comparire.

#### Scenario: una func di soli oggetti
- **WHEN** un corpo `native auto` è `o.a().b().c()` e si usa `--native`
- **THEN** compare la nota, i file C++ sono scritti e il codice di uscita è 0

### Requirement: verify e native auto
Gli esiti di `verify` su un programma SHALL essere gli stessi con e senza `native auto`, a ogni livello.

#### Scenario: un modulo segnato
- **WHEN** si aggiunge `module native auto` al posto di una prima riga vuota di un sorgente
- **THEN** `cpl2-verify --all` stampa le stesse righe di prima

### Requirement: Print nel codice tradotto

In un corpo `native auto` `v.Print()` SHALL dare lo stesso testo e gli stessi errori dell'interprete.

#### Scenario: un array
- **WHEN** una func `native auto` restituisce `a.Print()` con `a` uguale a `[1, 2]`
- **THEN** il risultato e' `[1,2]` con e senza la libreria

### Requirement: var default nei corpi tradotti
Un corpo `native auto` che dichiara `var default` SHALL essere traducibile e SHALL dare gli stessi risultati del corpo cpl2, con un contenitore nuovo a ogni esecuzione della
dichiarazione.

#### Scenario: conteggio e lista
- **WHEN** una func `native auto` dichiara `var default int n` e `var default array[int] a`, li riempie in un ciclo e viene chiamata due volte
- **THEN** le due chiamate danno lo stesso risultato, con la libreria e con `--no-native`

### Requirement: mod fra float in C++
In una func `native auto` `mod` con un operando `float` SHALL dare lo stesso valore dell'interprete.

#### Scenario: resto
- **WHEN** `func float! resto(float! a, float! b) native auto` esegue `result := a mod b` e si chiama `resto(-7.5, 2.0)`
- **THEN** il risultato e' `-1.5`, con e senza la libreria

### Requirement: Attributi ristretti nei corpi tradotti
Un corpo tradotto che scrive un attributo SHALL controllare il tipo che l'attributo ha nella classe dell'oggetto, anche quando il corpo e' di una base e la classe lo restringe con `redef`.

#### Scenario: int ristretto a int!
- **WHEN** un metodo `native auto` di `A` esegue `x := v` con `var int x`, `A` e' `not liskov`, l'oggetto e' di `class B(A)` con `redef int! x`, e `v` e' `nil`
- **THEN** l'assegnazione fallisce con lo stesso messaggio dell'interprete con `-c`

### Requirement: Metodi tradotti con dei post da mantenere
Una chiamata da un corpo tradotto a un metodo che deve mantenere dei `post` della base SHALL passare dall'interprete, che li controlla. Il segno `POSTS` SHALL NOT contare nell'impronta di una libreria: quelle gia' costruite restano valide.

#### Scenario: classe native auto
- **WHEN** una classe `native auto` ridefinisce un metodo senza rispettare il `post` della base
- **THEN** l'errore e' lo stesso che senza la libreria

### Requirement: L'uso prima dell'assegnazione nel codice tradotto

Un corpo `native auto` che legge un nome il cui tipo esclude `nil` prima che abbia un valore SHALL dare lo stesso errore, sulla stessa riga, del corpo cpl2 eseguito con `--typecheck`.

#### Scenario: variabile non assegnata
- **WHEN** un corpo `native auto` dichiara `var int! i` e la legge prima di assegnarla
- **THEN** l'errore e' `i: used before being assigned`, con la libreria e senza

### Requirement: own in un corpo tradotto
Una func, proc o metodo `native auto` che contiene `own`, anche con `when`, SHALL essere tradotto in C++. Le variabili SHALL essere prese e lasciate come nel corpo cpl2, anche quando il corpo o la condizione finiscono con un errore, e il messaggio e la riga SHALL essere gli stessi.

#### Scenario: un contatore
- **WHEN** quattro thread eseguono una proc `native auto` che fa mille volte `own n`, `n := n + 1`, `end`, con la libreria compilata
- **THEN** alla fine `n` vale 4000

#### Scenario: un errore nel corpo
- **WHEN** il corpo di `own n` in una proc `native auto` esegue `raise("ko")` dentro un `try`, e il `catch` esegue un altro `own n`
- **THEN** il secondo `own` prende la variabile

#### Scenario: aspettare
- **WHEN** una proc `native auto` lanciata con `start` esegue `own coda when coda.Len > 0` con la coda vuota, e poi il principale ci aggiunge un elemento
- **THEN** il thread esegue il corpo dopo l'aggiunta

### Requirement: Generatori tradotti
Un generatore `native auto`, dalla firma, dal modulo o dalla classe, SHALL essere tradotto in C++ e SHALL consegnare gli stessi elementi, nello stesso momento, del corpo cpl2. Le variabili, i cicli
aperti e gli oggetti SHALL restare com'erano da uno `yield` al successivo.

#### Scenario: module native auto
- **WHEN** un modulo `native auto` ha un generatore con `yield` in due `for` annidati e una func che lo scorre con `for each`
- **THEN** la libreria contiene tutti e due, e l'uscita e' la stessa con la libreria e con `--no-native`

#### Scenario: due generatori della stessa func
- **WHEN** si chiedono elementi a turno a `scala(1, 10)` e a `scala(100, -1)`
- **THEN** ognuno continua dal suo punto: `1`, `100`, `11`, `99`

### Requirement: Errori di un generatore tradotto
Un errore nel corpo tradotto di un generatore SHALL arrivare a chi consuma con la riga del corpo e SHALL finire il generatore. Il tipo di `yield` SHALL essere controllato anche senza `-c`.

#### Scenario: divisione per zero dopo il primo elemento
- **WHEN** il corpo consegna 7 e poi esegue `yield 10 div (n - n)`
- **THEN** il secondo `Next()` da' `integer division by zero` alla riga di quello `yield`, e poi `Eof()` e' `true`

### Requirement: Memoria di un generatore tradotto
Le variabili C++ di un generatore sospeso SHALL essere liberate quando finisce, quando si chiude con `Close` e quando non e' piu' raggiungibile.

#### Scenario: lasciato a meta'
- **WHEN** un programma crea molti generatori, ne chiede due elementi e li abbandona
- **THEN** la memoria delle loro variabili viene liberata

### Requirement: I corpi tradotti girano insieme
I corpi `native auto` SHALL girare insieme a quelli degli altri thread, con gli stessi risultati dei corpi cpl2. Un calcolo lungo in un corpo tradotto SHALL NOT bloccare gli altri thread fino alla sua fine.

#### Scenario: un calcolo lungo
- **WHEN** un thread esegue un ciclo tradotto che dura due secondi e un altro crea molti oggetti
- **THEN** il secondo va avanti durante i due secondi

### Requirement: start max in un corpo tradotto
Uno `start max` di una func `native auto` del modulo, con argomenti e risultato `int`, `float`, `bool` o `str`, assegnato a una variabile locale `thread[T]` usata solo per `Result()` e `Join()`, SHALL essere tradotto in C++. Senza posto la chiamata SHALL essere diretta, senza creare oggetti dell'interprete. Negli altri casi lo SHALL eseguire l'interprete.

#### Scenario: una ricorsione tradotta
- **WHEN** `f(n)` `native auto` esegue `var thread[int] a := start max 4 f(n-1)`, `var int b := f(n-2)`, `result := a.Result() + b`, e si chiama `f(30)` con la libreria compilata
- **THEN** il risultato e' quello del corpo cpl2, e `cpl2-comp --native` non dice che ci sono istruzioni eseguite dall'interprete

#### Scenario: un thread in un array
- **WHEN** un corpo `native auto` mette `start max 4 f(1)` in un `array[thread[int]]`
- **THEN** il risultato e' quello del corpo cpl2

### Requirement: Errori di start max in un corpo tradotto
Un errore di una chiamata lanciata da un corpo tradotto SHALL uscire dove uscirebbe nel corpo cpl2, con lo stesso messaggio, valore e riga. Uno che nessuno ha chiesto SHALL essere scritto alla fine del programma, che SHALL finire con codice 1.

#### Scenario: un errore da Result
- **WHEN** la func lanciata esegue `raise("ko")` e il corpo tradotto chiama `Result()` dentro un `try`
- **THEN** il `catch` riceve `ko` con la riga del `raise`

#### Scenario: un errore non chiesto
- **WHEN** la func lanciata esegue `raise("ko")` e il corpo tradotto finisce senza `Result()` ne' `Join()`
- **THEN** il programma prosegue, alla fine scrive l'errore su stderr ed esce con 1

### Requirement: start max tradotto dentro own
Un corpo tradotto che arriva a uno `start max` mentre il thread ha un `own` aperto SHALL dare l'errore `start: max cannot be used inside own`, come il corpo cpl2.

#### Scenario: chiamato da dentro own
- **WHEN** nel corpo di `own n` si chiama `g`, `native auto`, che esegue `start max 4 f(1)`
- **THEN** c'e' l'errore, con la libreria e senza
