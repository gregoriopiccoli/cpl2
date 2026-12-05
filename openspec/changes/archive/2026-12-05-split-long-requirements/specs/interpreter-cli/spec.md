## MODIFIED Requirements

### Requirement: Selezione del file da eseguire
L'interprete SHALL eseguire il p-code derivato dal percorso indicato come unico percorso
della command line, e SHALL misurarlo quando l'opzione di misura e' presente.

#### Scenario: Esecuzione del file indicato
- **WHEN** l'utente esegue `./interpreter fib.pcd` e `fib.pcd` e' un p-code valido
- **THEN** l'interprete carica ed esegue quel programma, come faceva quando il nome era scritto dentro il sorgente

#### Scenario: Nessun argomento
- **WHEN** l'utente esegue `./interpreter` senza argomenti
- **THEN** l'interprete stampa le istruzioni d'uso su stderr, non esegue nessun programma e termina con codice di uscita 1

#### Scenario: Piu' di un argomento
- **WHEN** l'utente esegue `./interpreter primo.pcd fib.pcd`
- **THEN** l'interprete segnala che accetta un solo argomento su stderr, non esegue nessun programma e termina con codice di uscita 1

#### Scenario: Flag `-bench` senza percorso
- **WHEN** l'utente esegue `./interpreter -b`
- **THEN** l'interprete stampa le istruzioni d'uso su stderr, non esegue e non misura nessun programma e termina con codice di uscita 1

#### Scenario: Flag `-bench` con piu' percorsi
- **WHEN** l'utente esegue `./interpreter -b primo.pcd fib.pcd`
- **THEN** l'interprete segnala la condizione su stderr, non misura nessun programma e termina con codice di uscita 1

#### Scenario: Argomento che sembra un'opzione
- **WHEN** l'utente esegue `./interpreter -w fib.pcd`
- **THEN** l'interprete segnala `-w` come opzione sconosciuta su stderr e termina con codice di uscita 1, senza cercare il file di nome `-w`

#### Scenario: Flag in posizione non riconosciuta
- **WHEN** l'utente esegue `./interpreter primo.pcd -b`
- **THEN** l'interprete riconosce `-b` anche in coda alla riga e misura `primo.pcd`, invece di segnalare che accetta un solo argomento

#### Scenario: Flag scritto con due trattini
- **WHEN** l'utente esegue `./interpreter --bench fib.pcd`
- **THEN** l'interprete riconosce `--bench` come opzione e misura `fib.pcd`

### Requirement: Derivazione del percorso da caricare
Il percorso caricato SHALL essere derivato dal nome di base del solo percorso indicato: se il
nome di base non contiene alcun punto, ad esso SHALL essere accodato `.pcd`; se ne contiene
uno, il percorso indicato SHALL essere usato invariato.

#### Scenario: Nome senza estensione
- **WHEN** l'utente esegue `./interpreter fib` e il file `fib.pcd` esiste
- **THEN** l'interprete carica ed esegue `fib.pcd`

#### Scenario: Nome gia' con estensione
- **WHEN** l'utente esegue `./interpreter fib.pcd`
- **THEN** l'interprete usa il percorso `fib.pcd` come indicato, senza appendere nulla

#### Scenario: Estensione diversa da `.pcd`
- **WHEN** l'utente esegue `./interpreter fib.cpl`
- **THEN** l'interprete tenta di caricare `fib.cpl` e segnala che il file non e' un p-code compilato, senza cercare `fib.pcd` al suo posto

#### Scenario: Punto nella directory e non nel nome di base
- **WHEN** l'utente esegue `./interpreter dir.d/x`
- **THEN** l'interprete carica `dir.d/x.pcd`, considerando il punto della directory come parte della directory

#### Scenario: File in una sottodirectory
- **WHEN** l'utente esegue `./interpreter test/simple_class` e `test/simple_class.pcd` esiste
- **THEN** l'interprete carica ed esegue `test/simple_class.pcd`

#### Scenario: Nome senza estensione per file accanto al sorgente
- **WHEN** l'utente esegue `./interpreter q` e il file `q.pcd` esiste nella directory corrente
- **THEN** l'interprete lo carica ed esegue correttamente

## ADDED Requirements

### Requirement: Le opzioni non contano come percorsi
Le opzioni SHALL poter comparire prima o dopo il percorso, con lo stesso effetto, e SHALL NOT
essere contate come percorsi.

#### Scenario: opzione dopo il percorso
- **WHEN** l'utente esegue `./interpreter x.pcd -c` e `x.pcd` e' un p-code valido
- **THEN** l'interprete esegue `x.pcd` con il check di tipo acceso, come con `./interpreter -c x.pcd`

#### Scenario: opzione che non e' un percorso
- **WHEN** l'utente esegue `./interpreter x.pcd -g`
- **THEN** l'interprete esegue `x.pcd` e poi stampa il report del GC, senza segnalare due percorsi

### Requirement: Senza un solo percorso l'interprete non esegue niente
Senza percorsi, con piu' di un percorso, o con l'opzione di misura senza percorsi, l'interprete
SHALL produrre le istruzioni d'uso su stderr e terminare con codice di uscita 1, senza eseguire
ne' misurare alcun programma, a meno che sia presente l'opzione di help: in quel caso vale il
requisito sull'opzione di help.

#### Scenario: solo un'opzione
- **WHEN** l'utente esegue `./interpreter -c`
- **THEN** l'interprete stampa le istruzioni d'uso su stderr, non esegue nessun programma e termina con codice di uscita 1

#### Scenario: help con due percorsi
- **WHEN** l'utente esegue `./interpreter -h primo.pcd fib.pcd`
- **THEN** l'interprete stampa le istruzioni d'uso su stdout e termina con codice di uscita 0, senza eseguire nessun programma

### Requirement: Il punto si cerca solo nel nome di base
Per decidere se accodare `.pcd`, il punto SHALL essere cercato solo nel nome di base, mai nella
directory, e la directory indicata SHALL essere conservata.

#### Scenario: directory con un punto e nome senza
- **WHEN** l'utente esegue `./interpreter a.b/c/x` e il file `a.b/c/x.pcd` esiste
- **THEN** l'interprete carica ed esegue `a.b/c/x.pcd`

#### Scenario: directory relativa esplicita
- **WHEN** l'utente esegue `./interpreter ./x` e il file `x.pcd` esiste nella directory corrente
- **THEN** l'interprete carica ed esegue `./x.pcd`

### Requirement: Esecuzione e misura usano la stessa derivazione
L'esecuzione normale e la misura SHALL caricare il file con la stessa regola di derivazione del
percorso, e un file che non si apre SHALL essere segnalato con il percorso derivato.

#### Scenario: misura di un nome senza estensione
- **WHEN** l'utente esegue `./interpreter -b x` e il file `x.pcd` esiste
- **THEN** l'interprete misura `x.pcd`

#### Scenario: file derivato assente
- **WHEN** l'utente esegue `./interpreter manca` e `manca.pcd` non esiste
- **THEN** su stderr compare `cannot open p-code file: manca.pcd` e il codice di uscita e' 1
