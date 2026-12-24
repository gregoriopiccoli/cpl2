## ADDED Requirements

### Requirement: Una classe native auto
`native auto` in fondo alla riga di `class`, dopo le basi e `<...>`, SHALL equivalere a `native auto` su ogni metodo della
classe che ha un corpo cpl2, `Init` e corpi separati compresi. SHALL NOT riguardare i metodi `abstract`, gli
inizializzatori degli attributi, le condizioni di `with`, gli invarianti e le classi derivate.

#### Scenario: gli esempi
- **WHEN** si esegue `compiler --build lista.cpl`, con `class lista native auto`, e poi `uso_lista.cpl`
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
- **WHEN** si esegue `compiler --build conti.cpl`, che comincia con `module native auto`, e poi `uso_lista.cpl`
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
- **THEN** `verify --all` stampa le stesse righe di prima

## MODIFIED Requirements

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
- **WHEN** `lista.cpl` contiene `class pesante(nodo)` con `func int doppio() native auto`, si esegue `compiler --build lista.cpl` e si chiama `doppio()` su un `pesante` con `peso` 5
- **THEN** il risultato è `10` e il corpo eseguito è quello C++

### Requirement: Che cosa si traduce
Ogni corpo `native auto` SHALL essere traducibile. Un costrutto senza una traduzione in C++ SHALL essere eseguito
dall'interprete, dall'interno del corpo C++: istanze, variabili del modulo e di altri moduli, generici, date, tuple, unioni,
`is`, `switch type`, `try` e chiamate di func non tradotte. Un corpo che usa solo valori semplici e i loro contenitori SHALL
continuare a non passare dall'interprete per le singole istruzioni.

#### Scenario: gli esempi
- **WHEN** si esegue `compiler --native` su `numeri.cpl`
- **THEN** esce con 0 e traduce le sei func

#### Scenario: una variabile del modulo
- **WHEN** il corpo di `a` esegue `contatore := contatore + 1`, con `contatore` una variabile del modulo, e si usa `--build`
- **THEN** la compilazione riesce e dopo due chiamate di `a` `contatore` è aumentato di 2

#### Scenario: Pow fra interi
- **WHEN** un corpo contiene `math.Pow(2, n)` con `n` di tipo `int!`
- **THEN** si traduce, e con e senza la libreria il risultato è un `int` per `n` uguale a 3 e un `float` per `n` uguale a -1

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

## REMOVED Requirements

### Requirement: Corpi non traducibili
**Reason**: ogni corpo si traduce; ciò che il C++ non sa fare lo esegue l'interprete.
**Migration**: nessuna. Una func che dava `cannot translate` ora si compila; se resta lenta compare una nota.

### Requirement: Parametri riassegnati e post
**Reason**: era un limite della traduzione, coperto dal corpo misto.
**Migration**: nessuna.

### Requirement: Contenitori non traducibili
**Reason**: `array[any]`, `Values`, `is` e gli altri casi sono eseguiti dall'interprete.
**Migration**: nessuna.
