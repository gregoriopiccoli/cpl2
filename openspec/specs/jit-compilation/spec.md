# jit-compilation Specification

## Purpose

Definisce l'opzione `--jit` dell'interprete, che ricompila automaticamente i sorgenti `.cpl` più
recenti del loro p-code prima di caricarli, per il programma principale e per i moduli importati.

## Requirements

### Requirement: L'opzione --jit esiste solo nella forma lunga

L'interprete SHALL riconoscere l'opzione `--jit`, senza valore, prima del programma
come le altre opzioni, e SHALL elencarla nelle istruzioni d'uso. Non SHALL esistere una forma
corta: `-j` SHALL essere un'opzione sconosciuta.

#### Scenario: opzione dopo il percorso
- **WHEN** l'utente esegue `./interpreter fib --jit`
- **THEN** l'interprete esegue `fib.pcd` senza ricompilare, con `--jit` come argomento del programma

#### Scenario: forma corta inesistente
- **WHEN** l'utente esegue `./interpreter -j fib`
- **THEN** l'interprete segnala `-j` come opzione sconosciuta su stderr e termina con codice di uscita 1

#### Scenario: istruzioni d'uso
- **WHEN** l'utente esegue `./interpreter --help`
- **THEN** l'elenco delle opzioni comprende `--jit`

### Requirement: Un sorgente più recente del p-code viene ricompilato

Con `--jit`, prima di caricare un p-code `<nome>.pcd` (programma principale o modulo importato)
l'interprete SHALL considerare come sorgente `<nome>.cpl` nella stessa directory. Se il sorgente
esiste e il p-code manca o ha una data di modifica strettamente precedente, l'interprete SHALL
compilarlo e poi caricare il p-code prodotto; altrimenti SHALL caricare il p-code esistente.

#### Scenario: sorgente modificato dopo la compilazione
- **WHEN** `fib.pcd` è stato compilato da `fib.cpl`, poi `fib.cpl` viene modificato per stampare `nuovo`, e l'utente esegue `./interpreter --jit fib`
- **THEN** l'interprete ricompila `fib.cpl` e stampa `nuovo`

#### Scenario: p-code aggiornato
- **WHEN** `fib.pcd` è più recente di `fib.cpl` e l'utente esegue `./interpreter --jit fib`
- **THEN** l'interprete non lancia il compilatore e esegue `fib.pcd`

#### Scenario: p-code assente
- **WHEN** esiste solo `fib.cpl` e l'utente esegue `./interpreter --jit fib`
- **THEN** l'interprete compila `fib.cpl`, crea `fib.pcd` e lo esegue

#### Scenario: modulo importato modificato
- **WHEN** il programma importa `q1`, `q1.cpl` è più recente di `q1.pcd` e l'utente esegue il programma con `--jit`
- **THEN** l'interprete ricompila `q1.cpl` prima di caricarlo

#### Scenario: senza --jit nulla cambia
- **WHEN** `fib.cpl` è più recente di `fib.pcd` e l'utente esegue `./interpreter fib`
- **THEN** l'interprete esegue il vecchio `fib.pcd` senza compilare

#### Scenario: modulo nativo
- **WHEN** il programma esegue `import time` e l'utente lo esegue con `--jit`
- **THEN** l'interprete usa il modulo nativo senza cercare `time.cpl`

### Requirement: Un p-code di un'altra versione viene ricompilato

Con `--jit`, se il sorgente `<nome>.cpl` esiste e il p-code `<nome>.pcd` ha l'intestazione di una
versione del p-code diversa da quella dell'interprete (o non ha un'intestazione cpl2 leggibile),
l'interprete SHALL compilarlo anche quando le date direbbero il contrario, e poi caricare il
p-code prodotto. Se il sorgente non esiste, il p-code SHALL essere rifiutato come senza `--jit`.

#### Scenario: p-code di una versione precedente
- **WHEN** `fib.pcd` è più recente di `fib.cpl` ma inizia con `#cpl20.0.1`, e l'utente esegue `./interpreter --jit fib`
- **THEN** l'interprete ricompila `fib.cpl`, `fib.pcd` inizia con `#cpl20.0.2` e il programma viene eseguito

#### Scenario: modulo importato di una versione precedente
- **WHEN** il programma importa `q1`, `q1.pcd` è più recente di `q1.cpl` ma ha l'intestazione `#cpl20.0.1`, e l'utente esegue il programma con `--jit`
- **THEN** l'interprete ricompila `q1.cpl` prima di caricarlo e l'`import` riesce

#### Scenario: versione precedente senza sorgente
- **WHEN** esiste solo `fib.pcd`, con l'intestazione `#cpl20.0.1`, e l'utente esegue `./interpreter --jit fib`
- **THEN** l'interprete non lancia il compilatore, su stderr compare `fib.pcd: p-code version 0.0.1, expected 0.0.2` e il codice d'uscita è 1

### Requirement: Con --jit il programma si indica anche con il sorgente

Con `--jit` il percorso del programma principale con estensione `.cpl` SHALL equivalere allo
stesso percorso con estensione `.pcd`. Un nome senza estensione SHALL restare `<nome>.pcd` e un
nome con un'altra estensione SHALL essere caricato com'è, senza sorgente da controllare.

#### Scenario: sorgente indicato in command line
- **WHEN** l'utente esegue `./interpreter --jit fib.cpl`
- **THEN** l'interprete applica la regola di ricompilazione a `fib.cpl` ed esegue `fib.pcd`

#### Scenario: estensione diversa
- **WHEN** l'utente esegue `./interpreter --jit fib.txt` e `fib.txt` non esiste
- **THEN** su stderr compare `cannot open p-code file: fib.txt` e il codice di uscita è 1

#### Scenario: senza --jit il sorgente non è accettato
- **WHEN** l'utente esegue `./interpreter fib.cpl`
- **THEN** l'interprete segnala che `fib.cpl` non è un p-code compilato

### Requirement: Né p-code né sorgente

Con `--jit`, se mancano sia `<nome>.pcd` sia `<nome>.cpl` il caricamento SHALL fallire con
`cannot open p-code file: <nome>.pcd (nor <nome>.cpl)` su stderr, senza lanciare il compilatore.

#### Scenario: programma assente
- **WHEN** l'utente esegue `./interpreter --jit manca` e non esistono né `manca.pcd` né `manca.cpl`
- **THEN** su stderr compare `cannot open p-code file: manca.pcd (nor manca.cpl)` e il codice di uscita è 1

### Requirement: Il compilatore è quello accanto all'interprete

L'interprete SHALL lanciare l'eseguibile `compiler` (`compiler.exe` su Windows) della directory
dell'eseguibile dell'interprete, anche quando è lanciato dal `PATH` o da un collegamento simbolico,
passandogli il percorso del sorgente. Se l'eseguibile non esiste SHALL fallire
con `jit: compiler not found: <percorso>` e codice di uscita 1.

#### Scenario: compilatore accanto all'interprete
- **WHEN** l'interprete è in `bin/` e l'utente esegue `bin/interpreter --jit fib` da un'altra directory
- **THEN** la compilazione usa `bin/compiler`

#### Scenario: interprete nel PATH
- **WHEN** `/opt/cpl2` è nel `PATH` e l'utente esegue `interpreter --jit fib` da un'altra directory
- **THEN** la compilazione usa `/opt/cpl2/compiler`

#### Scenario: compilatore mancante
- **WHEN** la directory dell'interprete non contiene `compiler` e serve una compilazione
- **THEN** su stderr compare `jit: compiler not found: <directory>/compiler` e il codice di uscita è 1

### Requirement: Una compilazione fallita ferma il caricamento

Se il compilatore termina con un codice diverso da 0, l'interprete SHALL scrivere su stderr, dopo
la diagnostica del compilatore, `jit: compilation of <sorgente> failed` e SHALL NOT eseguire il
p-code: il programma principale termina con codice di uscita 1, un `import` fallisce.

#### Scenario: errore di sintassi nel programma
- **WHEN** `fib.cpl` contiene un errore di sintassi alla riga 3 ed è più recente di `fib.pcd`, e l'utente esegue `./interpreter --jit fib`
- **THEN** su stderr compaiono una riga che inizia con `fib.cpl:3:` e contiene `syntax error`, e poi `jit: compilation of fib.cpl failed`; non viene eseguito niente e il codice di uscita è 1

#### Scenario: errore in un modulo importato
- **WHEN** il programma importa `q1` e `q1.cpl`, più recente di `q1.pcd`, non compila
- **THEN** su stderr compare `jit: compilation of q1.cpl failed` e l'esecuzione fallisce con `import failed: q1`

### Requirement: Ogni percorso si verifica una volta per processo

Con `--jit` la regola di ricompilazione SHALL essere applicata a ogni percorso al più una volta
per processo. Una compilazione riuscita SHALL NOT stampare niente. Con l'opzione di misura il
programma principale SHALL essere verificato, ed eventualmente compilato, prima della misura.

#### Scenario: compilazione silenziosa
- **WHEN** l'utente esegue `./interpreter --jit fib` e `fib.cpl` va ricompilato e compila senza errori
- **THEN** stdout e stderr contengono solo l'output del programma

#### Scenario: misura dopo la compilazione
- **WHEN** l'utente esegue `./interpreter -b --jit fib` e `fib.cpl` è più recente di `fib.pcd`
- **THEN** `fib.cpl` viene compilato una volta prima della misura e la misura esegue `fib.pcd`

### Requirement: --jit funziona su Linux e su Windows

Il comportamento di `--jit` SHALL essere lo stesso su Linux e su Windows con MinGW-w64, compresi
percorsi con spazi e con separatore `\` su Windows.

#### Scenario: percorso con spazi
- **WHEN** il sorgente è in `mia dir/fib.cpl` e l'utente esegue `./interpreter --jit "mia dir/fib"`
- **THEN** l'interprete compila ed esegue il programma come per un percorso senza spazi

#### Scenario: Windows
- **WHEN** su Windows l'utente esegue `interpreter.exe --jit fib` con `compiler.exe` accanto e `fib.cpl` più recente di `fib.pcd`
- **THEN** l'interprete lancia `compiler.exe fib.cpl` ed esegue il p-code aggiornato
