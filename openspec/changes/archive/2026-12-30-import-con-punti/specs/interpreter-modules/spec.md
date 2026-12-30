## ADDED Requirements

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

## MODIFIED Requirements

### Requirement: Creazione del simbolo del modulo nel contesto che importa

Dopo un caricamento riuscito, `import` SHALL creare nel contesto dell'importatore un simbolo il
cui nome è il nome importato, se è semplice, e il cui valore è il contesto del modulo; di un nome puntato il simbolo SHALL
essere il primo componente, una cartella (requisito «Le cartelle di moduli»). Il simbolo SHALL essere creato anche quando il
modulo era già in cache. Se il contesto dell'importatore ha già quel nome, anche per un `import`
ripetuto, `import` SHALL fallire con `<nome>: name already in context`.

#### Scenario: Nome semplice

- **WHEN** un programma esegue `import q1` e il modulo `q1` definisce al livello superiore `i`
- **THEN** nel contesto del programma esiste un simbolo `q1` che vale il contesto del modulo, e
  `q1.i` legge il valore di `i`

#### Scenario: Nome puntato

- **WHEN** un programma esegue `import a.x` e il modulo `x` definisce al livello superiore `i`
- **THEN** `a.x.i` legge il valore di `i`, e `x` è un nome non trovato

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
