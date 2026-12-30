# interpreter-modules Specification

## Purpose

Definisce come l'interprete risolve, carica ed esegue i moduli p-code richiesti da un comando
`import`, con una cache per nome e un contesto di esecuzione separato per ogni modulo.

## Requirements

### Requirement: Derivazione del percorso di un modulo dal nome

Un nome di modulo è una sequenza di identificatori separati da punto. L'interprete SHALL
derivare il percorso del modulo sostituendo ogni punto con un separatore di directory,
accodando il suffisso `.pcd` e cercando il risultato prima nella directory del p-code che contiene
il comando `import`, poi nelle altre cartelle di ricerca (spec `module-search`).

#### Scenario: Nome semplice

- **WHEN** un programma eseguito da `dir/mio.pcd` contiene `import a`
- **THEN** il primo file cercato è `dir/a.pcd`

#### Scenario: Nome puntato

- **WHEN** un programma eseguito da `dir/mio.pcd` contiene `import a.b.c`
- **THEN** il primo file cercato è `dir/a/b/c.pcd`

#### Scenario: Import dentro un modulo

- **WHEN** il modulo `dir/x/mod.pcd` contiene a sua volta `import a`
- **THEN** il primo file cercato è `dir/x/a.pcd`, nella directory del modulo che importa, e
  `dir/a.pcd` non si cerca, se `dir` non è fra le cartelle di `--path`

### Requirement: I moduli nativi prima dei file

Un nome che e' un modulo nativo (`time`, `file`) SHALL essere risolto prima di derivare il percorso: il modulo nativo vince su
un file con lo stesso nome.

#### Scenario: Modulo nativo

- **WHEN** accanto al programma esiste `time.pcd` (che stampa un testo) e il programma esegue
  `import time` e `? time.Dict`
- **THEN** il file non viene letto ne' eseguito e viene stampato `[Date,Milliseconds]`

### Requirement: Caricamento del p-code del modulo

Prima di eseguirlo, l'interprete SHALL caricare il modulo come un qualsiasi file `.pcd`, con
l'intestazione e la terminazione richieste dal formato. Se il file non si può aprire, non è
p-code cpl2 o è incompleto, anche quando ha solo l'intestazione, l'interprete SHALL riportare
la diagnosi su stderr e SHALL considerare fallito il caricamento, senza eseguire il modulo e
senza lasciare oggetti del modulo scartato bloccati fino alla fine del processo.

#### Scenario: Modulo valido

- **WHEN** il percorso derivato dal nome esiste, è p-code cpl2 valido e termina con il p-code
  di fine programma
- **THEN** il caricamento riesce e il modulo può essere eseguito

#### Scenario: Modulo assente

- **WHEN** il percorso derivato dal nome non esiste
- **THEN** l'interprete segnala il percorso su stderr e il modulo non viene eseguito

#### Scenario: File che non è p-code cpl2

- **WHEN** il percorso esiste ma non ha l'intestazione del formato
- **THEN** l'interprete segnala che non è un file cpl2 compilato e il modulo non viene eseguito

#### Scenario: P-code incompleto

- **WHEN** il percorso esiste ed è p-code cpl2 ma non termina con il p-code di fine programma
- **THEN** l'interprete segnala che il file ha errori e il modulo non viene eseguito

#### Scenario: Modulo incompleto con costanti

- **WHEN** il programma `u` esegue `import mm` e `mm.pcd` contiene costanti ma non termina con
  il p-code di fine programma
- **THEN** su stderr compaiono `mm.pcd has errors!` e `u:1: import failed: mm`, lo standard
  output non contiene il report del GC e il codice di uscita è 1

#### Scenario: Modulo con la sola intestazione

- **WHEN** il programma esegue `import hh` e `hh.pcd` contiene solo la riga di intestazione
- **THEN** su stderr compaiono `hh.pcd has errors!` e l'errore di `import`, l'interprete non
  termina in modo anomalo e il codice di uscita è 1

### Requirement: Esecuzione del modulo in un contesto separato

Ogni modulo SHALL essere eseguito in un contesto di esecuzione proprio, creato per il modulo,
che ha i builtin come superlivello. I nomi definiti al livello superiore del modulo SHALL NOT
diventare visibili nel contesto del programma che lo importa, e il contesto del modulo SHALL
restare vivo finché il processo esegue.

#### Scenario: I nomi del modulo non entrano nell'importatore

- **WHEN** un modulo definisce al livello superiore una variabile `x` e il programma che lo
  importa usa un nome `x` che non ha definito
- **THEN** il programma fallisce con l'errore di nome non trovato, perché il nome del modulo
  non è stato aggiunto al suo contesto

#### Scenario: Due moduli con lo stesso nome

- **WHEN** due moduli diversi definiscono al livello superiore una variabile con lo stesso
  nome e vengono importati dallo stesso programma
- **THEN** entrambi si eseguono senza l'errore di nome già presente nel contesto

#### Scenario: I builtin restano raggiungibili

- **WHEN** un modulo usa un builtin senza averlo definito
- **THEN** il modulo lo trova nel contesto dei builtin come superlivello del proprio contesto

#### Scenario: Stack del modulo vuoto

- **WHEN** l'esecuzione di un modulo termina
- **THEN** lo stack di esecuzione del modulo è vuoto, come al termine del programma principale

### Requirement: Cache dei moduli e import ciclici

L'interprete SHALL memorizzare in una cache, per nome completo, il programma e il contesto di ogni
modulo caricato. Un successivo `import` dello stesso file, con qualunque nome scritto, SHALL NOT rieseguire il modulo.
L'iscrizione in cache SHALL avvenire prima dell'esecuzione, così un import diretto o indiretto
dello stesso modulo non causa esecuzione ricorsiva.

#### Scenario: Doppio import

- **WHEN** un programma esegue `import a` e `import b`, il modulo `b` esegue a sua volta
  `import a`, e `a` produce un output quando viene eseguito
- **THEN** quell'output compare una sola volta e il programma termina senza errori

#### Scenario: Auto-import

- **WHEN** il modulo `a` contiene `import a` e un programma lo importa
- **THEN** il modulo si esegue una sola volta e il programma termina

#### Scenario: Import incrociato

- **WHEN** il modulo `a` importa `b` e il modulo `b` importa `a`, e un programma importa `a`
- **THEN** entrambi i moduli si eseguono una sola volta e il programma termina

#### Scenario: Lo stesso file con due nomi

- **WHEN** il programma esegue `import geo.base` e `import geo.api`, `geo/api` contiene `import base`, e il programma assegna
  `geo.base.x := 5`
- **THEN** `geo/base` si esegue una sola volta e una func di `geo/api` che legge `base.x` trova `5`

### Requirement: Creazione del simbolo del modulo nel contesto che importa

Dopo un caricamento riuscito, `import` SHALL creare nel contesto dell'importatore un simbolo il
cui nome è il nome importato, se è semplice, e il cui valore è il contesto del modulo; di un nome puntato il simbolo SHALL
essere il primo componente, una cartella (requisito «Le cartelle di moduli»). Il simbolo SHALL essere creato anche quando il
modulo era già in cache.

#### Scenario: Nome semplice

- **WHEN** un programma esegue `import q1` e il modulo `q1` definisce al livello superiore `i`
- **THEN** nel contesto del programma esiste un simbolo `q1` che vale il contesto del modulo, e
  `q1.i` legge il valore di `i`

#### Scenario: Nome puntato

- **WHEN** un programma esegue `import a.x` e il modulo `x` definisce al livello superiore `i`
- **THEN** `a.x.i` legge il valore di `i`, e `x` è un nome non trovato

### Requirement: Un import con un nome gia' presente

Se il contesto dell'importatore ha già il nome del simbolo, anche per un `import` ripetuto, `import` SHALL fallire con `<nome>: name
already in context`.

#### Scenario: Doppio import

- **WHEN** un programma esegue due volte `import q1`
- **THEN** il secondo `import` fallisce con `q1: name already in context`

#### Scenario: Nome locale già dichiarato

- **WHEN** un programma dichiara `var int q1 := 1` e poi esegue `import q1`
- **THEN** l'`import` fallisce con `q1: name already in context`

### Requirement: Nomi del modulo raggiungibili solo dal simbolo

`import` SHALL NOT copiare i nomi del modulo nel contesto dell'importatore: essi restano
raggiungibili solo attraverso il simbolo del modulo.

#### Scenario: Due moduli con lo stesso nome locale

- **WHEN** un programma importa `a.x` e poi `b.x`, ed entrambi i moduli sono caricabili
- **THEN** si usano come `a.x` e `b.x`

#### Scenario: Nome del modulo usato senza il simbolo

- **WHEN** un modulo definisce `i` e il programma che lo importa usa `i` senza qualificarlo
- **THEN** il programma fallisce con l'errore di nome non trovato

### Requirement: Un modulo gia' in cache non si ricarica

Quando si chiede di caricare un modulo il cui nome completo e' gia' nella cache, anche per il programma
principale, l'interprete SHALL restituire il modulo esistente senza leggere il file, senza
ricompilarlo con `--jit` e senza eseguirlo di nuovo. Un modulo in cache SHALL NOT essere
sostituito da un altro con lo stesso nome completo finche' la cache non viene svuotata.

#### Scenario: il programma principale importa se stesso
- **WHEN** il programma `p.pcd` stampa `1` e contiene `import p`
- **THEN** `1` compare una sola volta e l'esecuzione termina senza errori

#### Scenario: nessun modulo orfano
- **WHEN** lo stesso file viene caricato due volte come programma principale senza svuotare la cache
- **THEN** la seconda richiesta restituisce il modulo della prima, che non viene rieseguito, e a fine processo nessun modulo resta bloccato

### Requirement: from importa nomi copiandone valore e tipo

`from <modulo> import <n1>, ..., <nk>` SHALL caricare il modulo come `import` (cache, moduli
nativi, percorso relativo) e dichiarare nel contesto corrente, nell'ordine della lista, ciascun
nome con il valore e il tipo dichiarato che ha nel modulo in quel momento. Il nome importato SHALL
essere una copia: un'assegnazione nell'importatore non cambia il modulo e viceversa.

#### Scenario: variabile e funzione
- **WHEN** il modulo `a` dichiara `var int x := 1` e `func int f(int k)` che restituisce `k+x`, e il programma esegue `from a import x, f`, `? x` e `? f(2)`
- **THEN** stampa `1` e `3`

#### Scenario: copia, non legame
- **WHEN** con `x` che vale `1` nel modulo `a`, il programma esegue `from a import x` e `import a`, poi `a.x := 7`, `? x`, `x := 5` e `? a.x`
- **THEN** stampa `1` e `7`

#### Scenario: tipo copiato
- **WHEN** con `--typecheck`, dopo `from a import x` con `x` dichiarata `int` nel modulo, il programma esegue `x := "s"`
- **THEN** l'esecuzione fallisce con `x: value s is not compatible with type int`

#### Scenario: classe, enum e tipo
- **WHEN** il modulo dichiara una classe `C`, `enum colore rosso,verde` e `type int! intero`, e il programma li importa con `from`
- **THEN** il programma crea `C()`, stampa `colore.rosso` e usa `intero` come tipo come nel modulo

#### Scenario: modulo nativo
- **WHEN** il programma esegue `from time import Date` e `? (Date() is date)`
- **THEN** stampa `true`

### Requirement: from non crea il simbolo del modulo

`from <modulo> import ...` SHALL NOT dichiarare nel contesto corrente il simbolo del modulo:
solo i nomi elencati.

#### Scenario: modulo non visibile
- **WHEN** il programma esegue `from a import x` e poi `? a.x`
- **THEN** l'esecuzione fallisce con l'errore di nome non trovato per `a`

### Requirement: Errori di from

`from` SHALL fallire con `import failed: <modulo>` se il modulo non si carica; con
`from <modulo>: name '<nome>' not found` se il modulo non dichiara il nome o non gli ha ancora
assegnato un valore (i built-in visibili dal modulo non contano); con `<nome>: name already in context`
se il nome e' gia' presente nel contesto corrente.

#### Scenario: nome assente
- **WHEN** il programma esegue `from a import z` e `a` non dichiara `z`
- **THEN** l'esecuzione fallisce con `from a: name 'z' not found`

#### Scenario: built-in non importabile
- **WHEN** il programma esegue `from a import At`
- **THEN** l'esecuzione fallisce con `from a: name 'At' not found`

#### Scenario: nome gia' presente
- **WHEN** il programma dichiara `var int x` e poi esegue `from a import x`
- **THEN** l'esecuzione fallisce con `x: name already in context`

#### Scenario: modulo mancante
- **WHEN** il programma esegue `from manca import x` e non esiste `manca.pcd`
- **THEN** l'esecuzione fallisce con `import failed: manca`

### Requirement: La lista di from contiene solo nomi semplici

Il compilatore SHALL accettare dopo `from <modulo> import` solo nomi semplici separati da
virgole; un nome puntato SHALL essere un errore di sintassi. Il nome del modulo SHALL poter
restare puntato.

#### Scenario: nome puntato
- **WHEN** si compila `from a import b.c`
- **THEN** il compilatore segnala un errore di sintassi e il codice di uscita e' 1

#### Scenario: modulo puntato
- **WHEN** si compila ed esegue `from d.m import x` con `d/m.pcd` che dichiara `x`
- **THEN** il programma usa `x` senza errori

### Requirement: from rifiuta i nomi local
`from <modulo> import <nome>` SHALL fallire con `<nome> is local to module <modulo>` quando il modulo
dichiara `<nome>` come `local`; i nomi elencati prima di quello restano dichiarati, come per gli altri
errori di `from`.

#### Scenario: nome local
- **WHEN** il modulo `q1` dichiara `var int x := 5 local` e si esegue il modulo `m` con `from q1 import x`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `m:1: x is local to module q1`

#### Scenario: nome pubblico accanto
- **WHEN** il modulo `q1` dichiara `var int x := 5 local` e `var int y := 6`, e si esegue `from q1 import y`, `? y`
- **THEN** stampa `6`

### Requirement: Nome completo di un modulo

Ogni modulo caricato da un file SHALL avere un nome completo: il percorso del file dalla cartella del programma principale, o
dalla cartella di ricerca in cui e' stato trovato (spec `module-search`), senza estensione e con i punti al posto dei separatori. Il nome completo SHALL non dipendere da chi importa il modulo ne' da come il nome e'
scritto nell'`import`. Il programma principale SHALL avere come nome completo il suo nome di modulo.

#### Scenario: importato da due cartelle
- **WHEN** il programma esegue `import geo.base` e `import geo.api`, e `geo/api` contiene `import base` e `? base`
- **THEN** `geo/api` stampa `<module geo.base>`

#### Scenario: moduli nella cartella del programma
- **WHEN** il programma esegue `import q1` e `? q1`
- **THEN** stampa `<module q1>`

#### Scenario: moduli di una libreria
- **WHEN** `lib/tui/campo` contiene `import lista` e `? lista`, e il programma importa `tui.campo` dalla libreria
- **THEN** stampa `<module tui.lista>`

### Requirement: Il nome completo nei messaggi

La riga di un errore a runtime, `Module()` di un `error`, la stampa di un modulo, di una classe e di un'istanza SHALL mostrare il
nome completo del modulo. `import failed: <nome>` e gli errori di `from` SHALL mostrare il nome scritto nel comando.

#### Scenario: errore in un modulo di una sottocartella
- **WHEN** `geo/api` importa `base` e una func di `geo/base` fallisce alla riga 3 con `integer division by zero`
- **THEN** il messaggio e' `geo.base:3: integer division by zero`

#### Scenario: modulo che manca
- **WHEN** `geo/api` contiene `import manca` e il file non esiste
- **THEN** il messaggio finisce con `import failed: manca`

### Requirement: File diversi sono moduli diversi

Due `import` con lo stesso nome scritto, in cartelle diverse, SHALL caricare ognuno il file della propria cartella, come due
moduli distinti.

#### Scenario: due util
- **WHEN** esistono `a/util` con `chi` uguale ad `"a"` e `b/util` con `chi` uguale a `"b"`, `a/uno` e `b/due` contengono `import util` e `? util.chi`, e il programma importa `a.uno` e poi `b.due`
- **THEN** l'uscita e' `a` e poi `b`

### Requirement: Le cartelle di moduli

`import a.b.c` SHALL rendere il modulo raggiungibile come `a.b.c`: `a` SHALL essere una cartella che contiene la cartella `b`, che contiene
il modulo `c`. Un altro import con gli stessi primi componenti SHALL aggiungere alle stesse cartelle. Una cartella SHALL essere del modulo che
importa e contenere solo i suoi import. `Dict` SHALL elencarne i nomi; assegnarli SHALL essere un errore. Un nome che manca SHALL essere
`no module a.x has been imported`.

#### Scenario: due moduli nella stessa cartella
- **WHEN** un programma esegue `import geo.base`, `import geo.altro` e `? geo.Dict`
- **THEN** stampa `base` e `altro`, e si usano `geo.base` e `geo.altro`

#### Scenario: la stampa
- **WHEN** un programma esegue `import moduli.a.uno` e `? moduli, " ", moduli.a, " ", moduli.a.uno`
- **THEN** stampa `<module moduli> <module moduli.a> <module moduli.a.uno>`

#### Scenario: un modulo non importato
- **WHEN** dopo `import geo.base` si legge `geo.altro`
- **THEN** l'errore e' `no module geo.altro has been imported`

### Requirement: Un modulo e la cartella con lo stesso nome

Quando un modulo importa sia `geo` sia `geo.base`, in qualunque ordine, `geo` SHALL avere i nomi del modulo `geo` e i moduli importati dalla
cartella. Se il modulo `geo` ha un nome non `local` uguale, il secondo dei due import SHALL fallire con `import <nome scritto>: module geo
already has a name '<nome>'`.

#### Scenario: insieme
- **WHEN** `geo` dichiara `var int v := 1`, `geo/altro` dichiara `var int y := 4`, e il programma importa `geo.altro` e poi `geo`
- **THEN** `geo.v` vale `1` e `geo.altro.y` vale `4`

#### Scenario: lo stesso nome
- **WHEN** `geo` dichiara `v`, esiste `geo/v`, e il programma esegue `import geo` e `import geo.v`
- **THEN** il secondo fallisce con `import geo.v: module geo already has a name 'v'`
