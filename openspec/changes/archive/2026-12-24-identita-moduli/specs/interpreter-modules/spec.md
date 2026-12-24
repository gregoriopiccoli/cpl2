## ADDED Requirements

### Requirement: Nome completo di un modulo

Ogni modulo caricato da un file SHALL avere un nome completo: il percorso del file dalla cartella del programma principale, senza
estensione e con i punti al posto dei separatori. Il nome completo SHALL non dipendere da chi importa il modulo ne' da come il nome e'
scritto nell'`import`. Il programma principale SHALL avere come nome completo il suo nome di modulo.

#### Scenario: importato da due cartelle
- **WHEN** il programma esegue `import geo.base` e `import geo.api`, e `geo/api` contiene `import base` e `? base`
- **THEN** `geo/api` stampa `<module geo.base>`

#### Scenario: moduli nella cartella del programma
- **WHEN** il programma esegue `import q1` e `? q1`
- **THEN** stampa `<module q1>`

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

## MODIFIED Requirements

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
  `base.x := 5`
- **THEN** `geo/base` si esegue una sola volta e una func di `geo/api` che legge `base.x` trova `5`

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
