# class-states Specification

## Purpose

Gli stati delle istanze di una classe, dichiarati con blocchi `with <condizione> [<Nome>] ... end`
nel corpo della classe: un'istanza è in uno stato quando la condizione vale sui suoi campi, e ne
esce quando i campi cambiano. Uno stato con nome è un sottotipo della classe (`Classe.Nome`) e un
predicato sull'istanza; ogni stato è un pre implicito dei metodi del blocco e una condizione per
assegnare gli attributi del blocco.

## Requirements

### Requirement: Sintassi del with in una classe

Nel corpo di una classe `with <condizione> [<Nome>]`, a fine riga, SHALL aprire un blocco chiuso
da `end`, che contiene metodi, attributi, enum e altri blocchi `with`. La condizione SHALL
essere compilata come il corpo di un metodo: vede `this`, i campi e i metodi con il nome nudo e i
nomi del modulo. Il nome, se c'è, segue la condizione sulla stessa riga.

#### Scenario: classe con stati annidati
- **WHEN** si compila una classe con `with status=FStatus.Opened Opened`, che contiene `var FMode mode local`, il metodo `tell()` e un blocco annidato `with mode=FMode.R or mode=FMode.RW Readable` con il metodo `read()`
- **THEN** la compilazione riesce e la definizione della classe a runtime non lascia valori sulla pila

#### Scenario: condizione tra parentesi
- **WHEN** si scrive `with (status=FStatus.Opened) Opened`
- **THEN** è lo stesso stato di `with status=FStatus.Opened Opened`

#### Scenario: with senza nome
- **WHEN** si scrive `with handle > 0` seguito dai metodi e da `end`
- **THEN** la compilazione riesce e il blocco definisce uno stato senza nome

### Requirement: La condizione di uno stato annidato

La condizione effettiva di uno stato SHALL essere la congiunzione delle condizioni di tutti i
blocchi `with` che lo contengono, dal più esterno al proprio, valutate in quest'ordine con
cortocircuito: una condizione interna non si valuta se una esterna è falsa. Ogni condizione
SHALL dare un `bool`; altrimenti l'errore è `with: the condition is not a bool: <v>`.

#### Scenario: congiunzione
- **WHEN** `Readable` è annidato in `Opened` e un'istanza ha `status=FStatus.Closed` e `mode=FMode.R`
- **THEN** l'istanza non è in `File.Readable`

#### Scenario: condizione non booleana
- **WHEN** uno stato ha condizione `count` con `count` intero e si valuta su un'istanza
- **THEN** l'esecuzione fallisce con `with: the condition is not a bool: 3` (con il valore di `count`)

### Requirement: Uno stato con nome è un sottotipo della classe

Uno stato con nome `S` dichiarato nella classe `C` SHALL essere un membro costante di `C`, ereditato
dalle derivate, il cui valore è un tipo scritto `C.S`: contiene le istanze di `C` (e delle classi
che derivano da `C` o vi si conformano) per cui la condizione effettiva vale al momento del
controllo. Il tipo SHALL stampare `<m>.C.S`.

#### Scenario: is
- **WHEN** `f` è un `File` con `status=FStatus.Opened` e si valuta `(f is File.Opened)`, poi `f.close()` porta `status` a `Closed` e si rivaluta
- **THEN** la prima volta il risultato è `true`, la seconda `false`

#### Scenario: switch type
- **WHEN** `switch type f` ha `case File.Readable` e `case File.Opened`, e `f` è aperto in scrittura
- **THEN** si esegue il ramo `case File.Opened`

#### Scenario: classe derivata
- **WHEN** `D` deriva da `File`, `d` è un `D` aperto e si valuta `(d is File.Opened)` e `(d is D.Opened)`
- **THEN** entrambi danno `true`

#### Scenario: nil
- **WHEN** si valuta `(nil is File.Opened)`
- **THEN** il risultato è `false`

### Requirement: Il tipo di uno stato nelle dichiarazioni

Un tipo di stato SHALL essere ammesso in ogni posizione di tipo: variabili, parametri, risultati,
elementi di contenitori, unioni, alias. Con `--typecheck` un'assegnazione SHALL controllare la
condizione al momento dell'assegnazione, con le regole dei tipi delle classi (`nil` accettato,
salvo `!`). Il controllo non si ripete dopo.

#### Scenario: parametro
- **WHEN** con `--typecheck` si chiama `proc leggi(File.Readable f)` con un file chiuso
- **THEN** l'esecuzione fallisce con l'errore di tipo del parametro `f`

#### Scenario: senza typecheck
- **WHEN** senza `--typecheck` si chiama la stessa `leggi` con un file chiuso
- **THEN** il parametro viene legato senza controllo, come per ogni altro tipo

### Requirement: Sottotipi fra stati

Un tipo di stato SHALL essere sottotipo della propria classe e di ogni stato con nome che lo
contiene: `File.Readable` <= `File.Opened` <= `File`. Due stati diversi non annidati l'uno
nell'altro SHALL non essere sottotipi l'uno dell'altro.

#### Scenario: vincolo di un generico
- **WHEN** il modulo `m` dichiara `func [T<File.Opened>] int f(T x)` e scrive `f[File.Readable]`, poi `f[File]`
- **THEN** la prima istanziazione riesce, la seconda fallisce con `func m.f: m.File does not satisfy the constraint m.File.Opened of T`

### Requirement: Su un'istanza uno stato con nome è un predicato

Su un'istanza il nome di uno stato SHALL valere `true` o `false`, valutando la condizione
effettiva: `f.Opened`, `this.Opened` e `Opened` nudo in un metodo. Il predicato SHALL essere in
sola lettura (`f.Opened := x` è l'errore dei nomi costanti). Letto dalla classe (`File.Opened`)
SHALL dare il tipo.

#### Scenario: predicato da fuori
- **WHEN** `f` è aperto in lettura e si stampa `f.Opened, " ", f.Writable`
- **THEN** l'output è `true false`

#### Scenario: predicato in un post
- **WHEN** un metodo di `File` ha `post Opened and m="r" implies Readable` e il corpo apre in lettura
- **THEN** il post vale e la chiamata termina normalmente

### Requirement: I metodi di uno stato hanno un pre implicito

Un metodo dichiarato dentro uno o più blocchi `with` SHALL controllare all'ingresso la condizione
effettiva del blocco più interno, prima dei `pre` espliciti e prima di eseguire il corpo, per
ogni via di chiamata: con il punto, col nome nudo da un altro metodo, come valore preso prima,
con `inherited` o con la chiamata qualificata a una base. Un metodo fuori dai `with` SHALL non
avere pre impliciti.

#### Scenario: chiamata fuori stato
- **WHEN** il programma del modulo `m` chiama `f.read()` su un `File` chiuso
- **THEN** l'esecuzione fallisce con `read: the instance is not in state m.File.Opened`, perché è il primo stato falso della catena

#### Scenario: chiamata interna col nome nudo
- **WHEN** un metodo fuori dai `with` chiama `read()` col nome nudo mentre l'istanza è chiusa
- **THEN** l'esecuzione fallisce con lo stesso messaggio

#### Scenario: metodo preso prima
- **WHEN** si esegue `var any r := f.read`, poi `f.close()`, poi `r()`
- **THEN** l'esecuzione fallisce con `read: the instance is not in state m.File.Opened`

#### Scenario: stato senza nome
- **WHEN** un metodo `w()` sta in un `with handle > 0` senza nome, alla riga 7 della classe `C` del modulo `m`, e lo si chiama con `handle = 0`
- **THEN** l'esecuzione fallisce con `w: the instance is not in the with state of line 7 of m.C`

#### Scenario: pre esplicito dopo lo stato
- **WHEN** `write(str! s)` sta in `Writable` e ha `pre s.Len < 100`, e lo si chiama su un file chiuso con una stringa lunga
- **THEN** l'errore è quello dello stato, non quello del pre esplicito

### Requirement: Il pre implicito vale solo all'ingresso

Il pre implicito SHALL essere controllato una sola volta, all'ingresso del metodo: dentro il
corpo la condizione può diventare falsa senza errore, e il metodo SHALL terminare normalmente.

#### Scenario: transizione
- **WHEN** `close()` sta in `Opened` e assegna `status := FStatus.Closed`
- **THEN** la chiamata termina senza errore e dopo `f.Opened` è `false`

### Requirement: Gli attributi di uno stato sono protetti in scrittura

Un attributo dichiarato con `var` dentro uno o più blocchi `with` SHALL essere assegnabile solo
quando l'istanza è nello stato del blocco più interno che lo contiene, in ogni forma di scrittura
(nome nudo in un metodo, `this.x :=`, `o.x :=`). Fuori stato l'errore SHALL essere
`<x>: the instance is not in state <m>.<C>.<S>` (per uno stato senza nome, come per i metodi).
La lettura SHALL non essere controllata.

#### Scenario: scrittura nello stato
- **WHEN** `open()` sta in `Closed`, assegna prima `status := FStatus.Opened` e poi `mode := m`
- **THEN** la chiamata riesce

#### Scenario: scrittura fuori stato
- **WHEN** un metodo assegna `mode := FMode.R` mentre `status` è `Closed`
- **THEN** l'esecuzione fallisce con `mode: the instance is not in state m.File.Opened` alla riga dell'assegnazione

#### Scenario: lettura fuori stato
- **WHEN** un metodo legge `mode` mentre `status` è `Closed`
- **THEN** ottiene il valore corrente senza errore

### Requirement: La condizione può chiamare funzioni e metodi

La condizione di un `with` in una classe SHALL poter chiamare funzioni del modulo, built-in e
metodi della classe, con le regole di una qualunque espressione di un metodo, purché siano
**puri**: ogni chiamata della condizione SHALL controllare a runtime, prima di eseguire il
chiamato, che sia puro (vedi la capability `pure-functions`), altrimenti SHALL essere l'errore a
runtime `<nome> is not pure`. La condizione stessa non è una funzione pura: legge i campi
dell'istanza e i nomi del modulo come prima.

#### Scenario: funzione del modulo nella condizione
- **WHEN** una classe ha `with valido(handle) Pronto`, con `valido` func pura del modulo che restituisce `handle > 0`, e un'istanza ha `handle = 3`
- **THEN** la compilazione riesce e `(c is C.Pronto)` è `true`

#### Scenario: metodo nella condizione
- **WHEN** una classe ha `with aperto() Opened`, con `aperto` func pura della classe
- **THEN** la compilazione riesce e lo stato vale quando `aperto()` dà `true`

#### Scenario: funzione non pura nella condizione
- **WHEN** una classe ha `with valido(handle) Pronto`, con `valido` func del modulo senza `pure`, e si valuta `(c is C.Pronto)`
- **THEN** è l'errore a runtime `valido is not pure`

### Requirement: Errori di compilazione degli stati

Il compilatore SHALL rifiutare, contando l'errore:
- `Init` dentro un `with`, con `Init cannot be inside a with`;
- un attributo con inizializzatore dentro un `with`, con `an attribute inside a with cannot have an initializer`.

#### Scenario: Init in uno stato
- **WHEN** si compila una classe con `proc Init()` dentro un `with`
- **THEN** il compilatore segnala `Init cannot be inside a with`

### Requirement: Nomi doppi fra stati e membri

Un nome di stato uguale a un altro membro della classe e due metodi con lo stesso nome in `with`
diversi SHALL dare a runtime l'errore dei nomi già dichiarati, `<nome>: name already in context`:
non c'è dispatch per stato.

#### Scenario: metodi omonimi
- **WHEN** una classe ha `close()` sia in `with ... Closed` sia in `with ... Opened`
- **THEN** la definizione della classe fallisce con `close: name already in context`

### Requirement: Le ridefinizioni possono solo allargare lo stato

Un metodo dichiarato dentro un `with` di una classe derivata SHALL non ridefinire un metodo
ereditato: alla fine della classe l'errore è `class <m>.<D>: <f> redefines a method inside a with:
a redefinition can only widen the state`. Una ridefinizione fuori dai `with` SHALL essere ammessa
anche quando il metodo della base sta in un `with`, e non ha pre impliciti.

#### Scenario: ridefinizione più stretta
- **WHEN** `B` deriva da `A`, `A` ha `p()` fuori dai `with` e `B` ridefinisce `p()` dentro un `with`
- **THEN** la definizione di `B` fallisce con `class m.B: p redefines a method inside a with: a redefinition can only widen the state`

#### Scenario: ridefinizione più larga
- **WHEN** `A` ha `read()` in `Opened` e `B` ridefinisce `read()` fuori dai `with`
- **THEN** la definizione riesce e `b.read()` su un'istanza chiusa esegue il corpo di `B` senza errori di stato

### Requirement: Nessun costo senza stati

Una classe senza blocchi `with` SHALL produrre lo stesso p-code di prima del cambio. Il numero di
istruzioni eseguite da callgrind su `fib(22)`, su un ciclo di chiamate di metodi e su un ciclo di
scritture di attributi, in classi senza `with`, SHALL restare quello di prima, salvo variazioni
dell'avvio.

#### Scenario: p-code invariato
- **WHEN** si compilano le fixture esistenti di `test/` prima e dopo il cambio
- **THEN** il p-code è identico byte per byte

#### Scenario: callgrind
- **WHEN** si misurano `fib(22)`, un ciclo di metodi e un ciclo di `o.x :=` prima e dopo il cambio
- **THEN** il numero di istruzioni per chiamata e per scrittura è lo stesso

### Requirement: Il controllo di uno stato fuori dalla classe

Uno stato con nome di una classe, proprio o ereditato, SHALL poter essere controllato con `state o.Nome` e con `case Nome` in uno `switch state`, con lo stesso esito di `o.Nome`.

#### Scenario: stato ereditato
- **WHEN** `B` deriva da `A`, `A` dichiara lo stato `Pronto` e `b` e' un'istanza di `B` in quello stato
- **THEN** `state b.Pronto` non da' errore
