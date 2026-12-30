# local-modules Specification

## Purpose

Permette di dichiarare un modulo interno alla sua cartella (`module local`): lo importano solo i moduli della stessa cartella e la
facciata, il modulo con il nome della cartella, che decide che cosa esporre.

## Requirements

### Requirement: Dichiarazione module local

`module local` come prima istruzione di un sorgente SHALL dichiarare il modulo interno alla sua cartella. In un'altra posizione SHALL
essere l'errore di compilazione `'module local' must be the first statement`; nella sessione interattiva `'module local' is not
allowed in the interactive session`. Righe vuote e commenti prima SHALL essere ammessi.

#### Scenario: dopo un commento
- **WHEN** un sorgente comincia con un commento, poi `module local` e `var int x := 1`
- **THEN** si compila senza errori

#### Scenario: non in testa
- **WHEN** `module local` viene dopo `var int x`
- **THEN** la compilazione fallisce con `'module local' must be the first statement`

### Requirement: Modulo interno tradotto in C++

`module local native auto` SHALL dichiarare un modulo interno e avere l'effetto di `module native auto`.

#### Scenario: libreria di un modulo interno
- **WHEN** `geo/base` comincia con `module local native auto` e si compila con `--build`
- **THEN** la facciata `geo` lo usa con la libreria, e il programma non lo puo' importare

### Requirement: Chi puo' importare un modulo interno

Un modulo interno SHALL essere importabile, con `import` e con `from`, solo dai moduli della stessa cartella e dalla facciata: il
modulo il cui nome completo e' quello della cartella. Per ogni altro modulo SHALL essere l'errore a runtime `module <nome completo> is
local to <cartella>`, sulla riga del comando.

#### Scenario: stessa cartella
- **WHEN** `geo/base` e' interno, `geo/api` contiene `import base` e il programma importa `geo.api`
- **THEN** l'import riesce

#### Scenario: facciata
- **WHEN** `geo/base` e' interno e `geo`, accanto alla cartella, contiene `import geo.base`
- **THEN** l'import riesce

#### Scenario: programma
- **WHEN** `geo/base` e' interno e il programma `main` contiene alla riga 1 `import geo.base`
- **THEN** l'esecuzione termina con codice 1 e su stderr `main:1: module geo.base is local to geo`

#### Scenario: from
- **WHEN** `geo/base` e' interno e `main` contiene alla riga 1 `from geo.base import calcola`
- **THEN** su stderr compare `main:1: module geo.base is local to geo`

#### Scenario: cartella dentro la cartella
- **WHEN** `geo/sub/x` e' interno e `geo/api` contiene alla riga 1 `import sub.x`
- **THEN** il messaggio e' `geo.api:1: module geo.sub.x is local to geo.sub`

### Requirement: Un import rifiutato non esegue il modulo

Il controllo SHALL avvenire a ogni `import` e `from`, anche quando il modulo e' gia' caricato, e prima di eseguirne il codice.

#### Scenario: modulo non eseguito
- **WHEN** `geo/base` e' interno e stampa `base`, e `main` contiene `import geo.base`
- **THEN** `base` non viene stampato

#### Scenario: modulo gia' caricato
- **WHEN** `main` esegue `import geo`, che importa `geo.base`, e poi `import geo.base`
- **THEN** il secondo comando fallisce con `module geo.base is local to geo`

### Requirement: Programmi dentro la cartella

La cartella SHALL essere quella relativa al programma principale: un programma lanciato dalla cartella di un modulo interno lo SHALL
poter importare. Un modulo interno SHALL poter essere eseguito come programma.

#### Scenario: prova del gruppo
- **WHEN** `geo/base` e' interno e si esegue `./cpl2 geo/prova.pcd`, che contiene `import base`
- **THEN** l'import riesce

#### Scenario: modulo interno come programma
- **WHEN** si esegue `./cpl2 geo/base.pcd`
- **THEN** il modulo si esegue

### Requirement: Il simbolo di un modulo interno e' local

Il simbolo che `import` crea per un modulo interno SHALL essere un nome `local` di chi importa: usabile con il nome nudo, non
raggiungibile con il punto, con `from` ne' elencato da `Dict`. Dentro una cartella (`geo.base`) SHALL raggiungerlo solo il codice di chi l'ha
importato.

#### Scenario: accesso dalla facciata
- **WHEN** `geo` contiene `import geo.base`, con `geo/base` interno, e `main` esegue `import geo` e alla riga 2 `? geo.geo.base`
- **THEN** su stderr compare `main:2: base is local to module geo`

#### Scenario: from dalla facciata
- **WHEN** con gli stessi moduli `main` esegue `from geo import base`
- **THEN** l'errore e' `from geo: name 'base' not found`

### Requirement: Esporre nomi di un modulo interno

I nomi presi con `from` da un modulo interno e i `type` che ne nominano le classi SHALL essere nomi pubblici di chi li dichiara. Le
istanze delle classi interne SHALL potersi restituire e usare fuori dal gruppo.

#### Scenario: func e classe esposte
- **WHEN** `geo` contiene `from geo.base import calcola`, `import geo.base`, `type geo.base.punto punto` e una func `nuovo` che restituisce `geo.base.punto()`, e `main` esegue `? geo.calcola(4)`, `var geo.punto p := geo.nuovo()`, `? p`
- **THEN** stampa `8` e poi `<instance of geo.base.punto>`, senza errori

### Requirement: Retrieve carica un modulo interno

`Retrieve` SHALL caricare il modulo interno di un'istanza salvata, qualunque modulo la rilegga.

#### Scenario: riletta dal programma
- **WHEN** un file contiene `i geo.base.punto`, `geo/base` e' interno e il programma, che non importa niente di `geo`, chiama `Retrieve`
- **THEN** `Retrieve` restituisce l'istanza

### Requirement: Moduli interni di una libreria

Un modulo interno trovato in una cartella di `--path` o in `lib` SHALL essere importabile solo dai moduli della sua stessa cartella su disco e dalla sua facciata. Se sta direttamente nella cartella di ricerca il messaggio SHALL nominare quella cartella.

#### Scenario: dal programma
- **WHEN** `/opt/cpl2/lib/base` e' interno e il programma `main`, in un'altra cartella, contiene alla riga 1 `import base`
- **THEN** su stderr compare `main:1: module base is local to /opt/cpl2/lib`

#### Scenario: dalla libreria
- **WHEN** `lib/base` e' interno, `lib/tui` contiene `import base` e il programma importa `tui`
- **THEN** l'import riesce
