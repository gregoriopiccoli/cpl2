# interpreter-cli Specification

## Purpose

Definisce il contratto della command line dell'interprete cpl2: quale file p-code viene
eseguito e come il nome indicato viene trasformato in un percorso, cosa succede quando
l'argomento manca o sono in piu', e come vengono riportati i file che non si possono
caricare.

## Requirements

### Requirement: Selezione del file da eseguire
L'interprete SHALL eseguire il p-code derivato dal primo argomento che non e' una sua opzione, e SHALL
misurarlo quando l'opzione di misura e' presente. Gli argomenti successivi sono del programma.

#### Scenario: Esecuzione del file indicato
- **WHEN** l'utente esegue `./interpreter fib.pcd` e `fib.pcd` e' un p-code valido
- **THEN** l'interprete carica ed esegue quel programma, come faceva quando il nome era scritto dentro il sorgente

#### Scenario: Nessun argomento
- **WHEN** l'utente esegue `./interpreter` senza argomenti
- **THEN** l'interprete stampa le istruzioni d'uso su stderr, non esegue nessun programma e termina con codice di uscita 1

#### Scenario: Piu' di un argomento
- **WHEN** l'utente esegue `./interpreter primo.pcd fib.pcd`
- **THEN** l'interprete esegue `primo.pcd`, con `fib.pcd` come suo argomento

#### Scenario: Flag `-bench` senza percorso
- **WHEN** l'utente esegue `./interpreter -b`
- **THEN** l'interprete stampa le istruzioni d'uso su stderr, non esegue e non misura nessun programma e termina con codice di uscita 1

#### Scenario: Flag `-bench` con piu' percorsi
- **WHEN** l'utente esegue `./interpreter -b primo.pcd fib.pcd`
- **THEN** l'interprete misura `primo.pcd`, con `fib.pcd` come suo argomento

#### Scenario: Argomento che sembra un'opzione
- **WHEN** l'utente esegue `./interpreter -w fib.pcd`
- **THEN** l'interprete segnala `-w` come opzione sconosciuta su stderr e termina con codice di uscita 1, senza cercare il file di nome `-w`

#### Scenario: Flag in posizione non riconosciuta
- **WHEN** l'utente esegue `./interpreter primo.pcd -b`
- **THEN** l'interprete esegue `primo.pcd` una volta, con `-b` come suo argomento

#### Scenario: Flag scritto con due trattini
- **WHEN** l'utente esegue `./interpreter --bench fib.pcd`
- **THEN** l'interprete riconosce `--bench` come opzione e misura `fib.pcd`

### Requirement: Senza un solo percorso l'interprete non esegue niente
Senza percorso, salvo con l'opzione interattiva o con quella dei test dell'interprete, l'interprete SHALL produrre le istruzioni
d'uso su stderr e terminare con codice di uscita 1, senza eseguire ne' misurare alcun programma, a meno che sia
presente l'opzione di help: in quel caso vale il requisito sull'opzione di help.

#### Scenario: solo un'opzione
- **WHEN** l'utente esegue `./interpreter -c`
- **THEN** l'interprete stampa le istruzioni d'uso su stderr, non esegue nessun programma e termina con codice di uscita 1

#### Scenario: help con due percorsi
- **WHEN** l'utente esegue `./interpreter -h primo.pcd fib.pcd`
- **THEN** l'interprete stampa le istruzioni d'uso su stdout e termina con codice di uscita 0, senza eseguire nessun programma

#### Scenario: interattivo senza percorso
- **WHEN** l'utente esegue `./interpreter -i` con lo standard input vuoto
- **THEN** l'interprete non stampa le istruzioni d'uso e termina con codice di uscita 0

### Requirement: Le istruzioni d'uso elencano le opzioni dichiarate
Le istruzioni d'uso dell'interprete SHALL riportare, per ogni opzione che l'interprete
riconosce, tutte le grafie con cui e' accettata e che cosa fa, piu' le due righe che spiegano
la derivazione del percorso e il terminatore `--`. Le istruzioni d'uso vanno su stderr quando
accompagnano un errore di command line, con codice di uscita 1, e sullo standard output quando
sono richieste con l'opzione di help, con codice di uscita 0.

#### Scenario: L'uso nomina le tre grafie dell'opzione di misura
- **WHEN** l'utente esegue `./interpreter` senza argomenti e legge stderr
- **THEN** le istruzioni d'uso riportano che il file si misura con `--bench` o `-b`, e non riportano `bench` come terza grafia accettata

#### Scenario: L'uso resta su stderr
- **WHEN** l'utente esegue `./interpreter -z fib.pcd` ridirigendo stderr su `/dev/null`
- **THEN** lo standard output non contiene le istruzioni d'uso ne' la segnalazione dell'opzione sconosciuta

#### Scenario: L'help elenca se stesso
- **WHEN** l'utente esegue `./interpreter --help` e legge lo standard output
- **THEN** le istruzioni d'uso riportano che l'help si chiede con `--help` o `-h`

#### Scenario: L'help esplicito va sullo standard output
- **WHEN** l'utente esegue `./interpreter --help` ridirigendo stderr su `/dev/null`
- **THEN** lo standard output contiene le istruzioni d'uso per intero, comprese le righe sulla derivazione `.pcd` e sul terminatore `--`

### Requirement: Opzione di tipo-check `--typecheck` e `-c`
L'interprete SHALL riconoscere l'opzione di tipo-check con le due grafie `--typecheck` e `-c`,
prima del percorso, come opzione senza valore. Quando l'opzione e'
presente, l'esecuzione o la misura del p-code indicato SHALL avvenire con il check di tipo
attivato; quando e' assente, il check resta disattivato. La grafia a un solo trattino
`-typecheck` non esiste: resta opzione sconosciuta.

#### Scenario: Nome lungo dell'opzione
- **WHEN** l'utente esegue `./interpreter --typecheck type_check_err.pcd` e il file e' un p-code valido
- **THEN** l'interprete esegue il programma con il check di tipo attivato, come descritto nella spec `type-checking`

#### Scenario: Nome corto dell'opzione
- **WHEN** l'utente esegue `./interpreter -c type_check_err.pcd`
- **THEN** l'interprete esegue il programma con il check di tipo attivato, come con la grafia `--typecheck`

#### Scenario: Opzione in coda alla riga
- **WHEN** l'utente esegue `./interpreter type_check_err.pcd -c`
- **THEN** l'interprete esegue il programma senza il check, con `-c` come suo argomento

#### Scenario: Opzione senza valore richiesta male
- **WHEN** l'utente esegue `./interpreter -c=on type_check_err.pcd`
- **THEN** l'interprete segnala su stderr che `-c` non accetta un valore, insieme alle istruzioni d'uso, e termina con codice di uscita 1

#### Scenario: Grafia a un solo trattino
- **WHEN** l'utente esegue `./interpreter -typecheck type_check_err.pcd`
- **THEN** l'interprete segnala `-typecheck` come opzione sconosciuta su stderr insieme alle istruzioni d'uso, non esegue nessun programma e termina con codice di uscita 1

#### Scenario: Insieme all'opzione di misura
- **WHEN** l'utente esegue `./interpreter -b -c fib.pcd` e `fib.pcd` e' un p-code valido
- **THEN** l'interprete misura `fib.pcd` eseguendolo con il check di tipo attivato, e nessuna opzione richiede l'altra

#### Scenario: Ripetizione della stessa opzione
- **WHEN** l'utente esegue `./interpreter --typecheck -c fib.pcd`
- **THEN** l'interprete esegue `fib.pcd` una sola volta con il check attivato, senza segnalare alcun errore per la ripetizione

#### Scenario: Insieme al terminatore `--`
- **WHEN** l'utente esegue `./interpreter -c -- fib.pcd`
- **THEN** l'interprete esegue `fib.pcd` con il check attivato, perche' `fib.pcd` segue il terminatore e resta un percorso

#### Scenario: Le istruzioni d'uso elencano l'opzione
- **WHEN** l'utente esegue `./interpreter --help` e legge lo standard output
- **THEN** le istruzioni d'uso riportano che il check di tipo si attiva con `--typecheck` o `-c` e che cosa fa, generate dalla stessa tabella delle altre opzioni

### Requirement: Opzione di help `-h` e `--help`
L'interprete SHALL riconoscere l'opzione di help con le due grafie `--help` e `-h`, prima del percorso. Quando l'opzione e' presente SHALL stampare le
istruzioni d'uso sullo standard output, SHALL NOT eseguire ne' misurare alcun programma e
SHALL terminare con codice di uscita 0, qualunque cosa contenga il resto della riga. Le
diagnostiche di command line sbagliata hanno la precedenza sull'help. Dopo il terminatore
`--` l'opzione non e' riconosciuta e vale come percorso.

#### Scenario: Help con il nome corto
- **WHEN** l'utente esegue `./interpreter -h`
- **THEN** l'interprete stampa le istruzioni d'uso sullo standard output, non esegue ne' misura nessun programma e il codice di uscita e' 0

#### Scenario: Help con il nome lungo
- **WHEN** l'utente esegue `./interpreter --help`
- **THEN** l'interprete stampa le istruzioni d'uso sullo standard output e il codice di uscita e' 0, come con la grafia `-h`

#### Scenario: Help con un percorso presente
- **WHEN** l'utente esegue `./interpreter -h fib.pcd` e `fib.pcd` e' un p-code valido
- **THEN** l'interprete stampa l'help sullo standard output e termina con codice 0, senza eseguire `fib.pcd` e senza produrre alcuna tabella di misura

#### Scenario: Help in coda alla riga
- **WHEN** l'utente esegue `./interpreter fib.pcd -h` e `fib.pcd` e' un p-code valido
- **THEN** l'interprete esegue `fib.pcd`, con `-h` come suo argomento

#### Scenario: Help insieme all'opzione di misura
- **WHEN** l'utente esegue `./interpreter -h -b fib.pcd` e `fib.pcd` e' un p-code valido
- **THEN** l'interprete stampa l'help sullo standard output e termina con codice 0, senza misurare `fib.pcd`

#### Scenario: Stessa opzione ripetuta
- **WHEN** l'utente esegue `./interpreter -h --help`
- **THEN** l'interprete stampa l'help una sola volta e non segnala alcun errore per la ripetizione

#### Scenario: Help che non accetta un valore
- **WHEN** l'utente esegue `./interpreter -h=x`
- **THEN** l'interprete segnala su stderr che `-h` non accetta un valore, con le istruzioni d'uso su stderr e codice di uscita 1, e non stampa alcun help sullo standard output

#### Scenario: Opzione sconosciuta insieme all'help
- **WHEN** l'utente esegue `./interpreter -h -z fib.pcd`
- **THEN** l'interprete segnala su stderr `-z` come opzione sconosciuta insieme alle istruzioni d'uso, non stampa l'help sullo standard output e termina con codice di uscita 1

#### Scenario: Help dopo il terminatore
- **WHEN** l'utente esegue `./interpreter -- -h` e il file `-h.pcd` esiste
- **THEN** l'interprete tratta `-h` come un percorso e carica `-h.pcd`, perche' dopo `--` gli argomenti sono percorsi

#### Scenario: L'help non viene cercato come file
- **WHEN** l'utente esegue `./interpreter --help` e non esiste alcun file di nome `--help.pcd` ne' `-h.pcd`
- **THEN** l'interprete stampa l'help ed esce con 0, senza tentare di aprire quei file

### Requirement: Riconoscimento delle opzioni
Un argomento prima del percorso che inizia con `-` e non e' il solo `-` SHALL essere trattato come opzione, non
come percorso. Un'opzione SHALL essere riconosciuta
dal nome lungo (`--bench`, `--help`) o dal nome corto (`-b`, `-h`), e `--` SHALL terminare il
riconoscimento: l'argomento successivo a `--` e' il percorso. `-` da solo non e' un'opzione.

#### Scenario: Nome lungo dell'opzione
- **WHEN** l'utente esegue `./interpreter --bench fib.pcd`
- **THEN** l'interprete riconosce `--bench` come opzione e misura `fib.pcd`

#### Scenario: Opzione corta
- **WHEN** l'utente esegue `./interpreter -b fib.pcd`
- **THEN** l'interprete riconosce `-b` come la stessa opzione di `--bench` e misura `fib.pcd`

#### Scenario: Opzione corta unita al valore
- **WHEN** l'utente esegue `./interpreter -b=on fib.pcd`
- **THEN** l'interprete segnala che `-b` non accetta un valore, su stderr, con le istruzioni d'uso e codice di uscita 1

#### Scenario: Opzione sconosciuta corta
- **WHEN** l'utente esegue `./interpreter -z fib.pcd`
- **THEN** su stderr compare un messaggio che segnala `-z` come opzione sconosciuta insieme alle istruzioni d'uso, non viene eseguito ne' misurato nulla e il codice di uscita e' 1

#### Scenario: Percorso con directory esplicita
- **WHEN** l'utente esegue `./interpreter ./-b` e il file `./-b.pcd` esiste
- **THEN** l'interprete carica `./-b.pcd`, perche' il percorso e' `./-b` e non inizia con `-`

#### Scenario: Terminatore `--`
- **WHEN** l'utente esegue `./interpreter -- --bench` e il file `--bench.pcd` esiste
- **THEN** l'interprete carica il file di nome `--bench.pcd`, perche' dopo `--` gli argomenti sono percorsi

#### Scenario: Percorso dopo il terminatore
- **WHEN** l'utente esegue `./interpreter --bench -- fib.pcd`
- **THEN** l'interprete misura `fib.pcd`, perche' `fib.pcd` segue il terminatore e resta un percorso

#### Scenario: Il solo trattino non e' un'opzione
- **WHEN** l'utente esegue `./interpreter -`
- **THEN** l'interprete non cerca alcuna opzione `-` e tratta `-` come un percorso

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

#### Scenario: estensione qualunque usata invariata
- **WHEN** l'utente esegue `./interpreter y.txt` e `y.txt` non esiste
- **THEN** su stderr compare `cannot open p-code file: y.txt`, senza cercare `y.pcd`, e il codice di uscita e' 1

#### Scenario: nome di base corto con estensione
- **WHEN** l'utente esegue `./interpreter x.pc` e `x.pc` contiene un p-code valido
- **THEN** l'interprete carica ed esegue `x.pc`

#### Scenario: file con il nome di un modulo nativo
- **WHEN** l'utente esegue `./interpreter time.pcd` e `time.pcd` e' un programma che stampa `sono il file`
- **THEN** l'interprete esegue il file e stampa `sono il file`, invece di caricare il modulo nativo `time`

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

### Requirement: Diagnostica e codice di uscita per un file non caricabile
Se il file derivato non puo' essere aperto, non e' un p-code compilato, oppure contiene
errori di compilazione o e' incompleto, anche quando ha solo l'intestazione, l'interprete SHALL
riportare la condizione su stderr identificando il percorso del file, SHALL NOT eseguire il
programma e SHALL terminare con codice di uscita 1. Tali diagnostiche SHALL NOT essere scritte
sullo standard output, che senza `--gc` SHALL restare vuoto.

#### Scenario: File inesistente
- **WHEN** l'utente esegue `./interpreter non_esiste`
- **THEN** su stderr compare un messaggio che indica che `non_esiste.pcd` non puo' essere aperto, non viene eseguito nulla e il codice di uscita e' 1

#### Scenario: File che non e' un p-code
- **WHEN** l'utente esegue `./interpreter primo.cpl`
- **THEN** su stderr compare `primo.cpl: not a compiled cpl2 file` e il codice di uscita e' 1

#### Scenario: P-code con errori di compilazione
- **WHEN** l'utente esegue `./interpreter rotto.pcd`, prodotto da un sorgente con errori di sintassi
- **THEN** su stderr compare un messaggio che indica che il file ha errori, il programma non viene eseguito e il codice di uscita e' 1

#### Scenario: L'output del programma resta su stdout
- **WHEN** un p-code valido viene eseguito con successo e il programma stampa qualcosa
- **THEN** l'output del programma compare sullo standard output, non viene dirottato e non viene mescolato alle diagnostiche

#### Scenario: P-code incompleto con costanti
- **WHEN** l'utente esegue `./interpreter t.pcd`, dove `t.pcd` contiene costanti intere e stringa ma non termina con `PCODEEND`
- **THEN** su stderr compare `t.pcd has errors!`, lo standard output e' vuoto (nessun report del GC) e il codice di uscita e' 1

#### Scenario: P-code con la sola intestazione
- **WHEN** l'utente esegue `./interpreter h.pcd`, dove `h.pcd` contiene solo la riga di intestazione, con o senza a capo finale
- **THEN** su stderr compare `h.pcd has errors!`, l'interprete non termina in modo anomalo e il codice di uscita e' 1

### Requirement: Codice di uscita in caso di esecuzione
Quando il file caricato e' un p-code valido e il programma arriva in fondo, l'interprete
SHALL terminare con codice di uscita 0.

#### Scenario: Programma eseguito fino in fondo
- **WHEN** l'utente esegue `./interpreter primo.pcd` e il programma termina normalmente
- **THEN** il codice di uscita dell'interprete e' 0

### Requirement: Misura di un p-code con il flag `-bench`
Quando l'opzione di misura e' presente, l'interprete SHALL caricare il p-code derivato
dal percorso indicato e SHALL eseguirlo ripetutamente dentro il ciclo di misura,
riportando su stdout la tabella di nanobench invece della singola esecuzione. L'opzione di
misura SHALL essere riconosciuta con le due grafie `--bench` e `-b`; `-bench`, con un solo
trattino, SHALL essere trattata come opzione sconosciuta. La derivazione del percorso e' quella
descritta nel requisito sulla derivazione.

#### Scenario: Misura del file indicato
- **WHEN** l'utente esegue `./interpreter -b fib.pcd` e `fib.pcd` e' un p-code valido
- **THEN** l'interprete carica `fib.pcd`, lo esegue piu' volte dentro il ciclo di misura e stampa su stdout la tabella dei tempi

#### Scenario: Grafia con un solo trattino
- **WHEN** l'utente esegue `./interpreter -bench fib.pcd` e `fib.pcd` e' un p-code valido
- **THEN** l'interprete segnala `-bench` come opzione sconosciuta su stderr con le istruzioni d'uso e il codice di uscita e' 1, e non misura `fib.pcd`

#### Scenario: Misura con il nome lungo dell'opzione
- **WHEN** l'utente esegue `./interpreter --bench fib.pcd` e `fib.pcd` e' un p-code valido
- **THEN** l'interprete misura `fib.pcd`

#### Scenario: Misura con il nome corto dell'opzione
- **WHEN** l'utente esegue `./interpreter -b fib.pcd` e `fib.pcd` e' un p-code valido
- **THEN** l'interprete misura `fib.pcd`, come con la grafia `--bench`

#### Scenario: Misura con l'opzione dopo il percorso
- **WHEN** l'utente esegue `./interpreter fib.pcd -b` e `fib.pcd` e' un p-code valido
- **THEN** l'interprete esegue `fib.pcd` una volta, senza misura, con `-b` come suo argomento

#### Scenario: Stessa opzione ripetuta
- **WHEN** l'utente esegue `./interpreter --bench -b fib.pcd`
- **THEN** l'interprete misura `fib.pcd` una sola volta, e non segnala alcun errore per la ripetizione

#### Scenario: Misura di un nome senza estensione
- **WHEN** l'utente esegue `./interpreter -b fib` e il file `fib.pcd` esiste
- **THEN** l'interprete misura `fib.pcd`, non un file di nome `fib`

#### Scenario: Misura di un percorso con punto nella directory
- **WHEN** l'utente esegue `./interpreter -b dir.d/x` e il file `dir.d/x.pcd` esiste
- **THEN** l'interprete misura `dir.d/x.pcd`, considerando il punto della directory come parte della directory

#### Scenario: Misura di un p-code prodotto dal compilatore
- **WHEN** il compilatore traduce un sorgente in una sottodirectory, per esempio `tmp/sub/mio.cpl` in `tmp/sub/mio.pcd`, e l'utente esegue `./interpreter -b tmp/sub/mio`
- **THEN** l'interprete misura `tmp/sub/mio.pcd`, il file appena prodotto dal compilatore nella sottodirectory

#### Scenario: La tabella di misura resta su stdout
- **WHEN** la misura di `./interpreter -b primo.pcd` termina
- **THEN** l'output del programma misurato e la tabella dei tempi compaiono sullo standard output; il rapporto del GC li segue solo con `--gc`, come nelle esecuzioni normali

### Requirement: Esito del caricamento in modalita' bench
In modalita' bench il codice di uscita SHALL dipendere dal caricamento del file e non
dalla misura: se il file e' caricabile l'interprete esegue la misura e termina con codice
0, se non e' caricabile SHALL riportare su stderr, una volta sola, la stessa diagnostica della
modalita' normale, nominando il percorso derivato, SHALL NOT eseguire alcuna misura e SHALL
terminare con codice di uscita 1.

#### Scenario: File inesistente
- **WHEN** l'utente esegue `./interpreter -b non_esiste`
- **THEN** su stderr compare il messaggio che indica che `non_esiste.pcd` non puo' essere aperto, non viene prodotta alcuna tabella di misura e il codice di uscita e' 1

#### Scenario: File che non e' un p-code
- **WHEN** l'utente esegue `./interpreter -b primo.cpl`
- **THEN** su stderr compare `primo.cpl: not a compiled cpl2 file`, non viene prodotta alcuna tabella di misura e il codice di uscita e' 1

#### Scenario: File caricabile
- **WHEN** l'utente esegue `./interpreter -b primo.pcd` e il file e' un p-code valido
- **THEN** su stdout compare la tabella di misura e il codice di uscita e' 0

#### Scenario: La diagnostica non finisce su stdout
- **WHEN** l'utente esegue `./interpreter -b non_esiste` e ridirige stderr su `/dev/null`
- **THEN** lo standard output non contiene la diagnostica e non contiene alcuna tabella di misura

#### Scenario: La diagnostica compare una volta sola
- **WHEN** l'utente esegue `./interpreter -b non_esiste`
- **THEN** su stderr il messaggio che indica che `non_esiste.pcd` non puo' essere aperto compare esattamente una volta

### Requirement: Il nome di modulo del programma principale
Il programma principale SHALL avere come nome di modulo il nome di base del percorso caricato
senza l'estensione, cioe' senza la parte dall'ultimo punto in poi; senza punto, il nome di base
intero. Il nome SHALL comparire nei messaggi d'errore runtime e nella stampa di `thismodule`.

#### Scenario: nome da un percorso con estensione
- **WHEN** l'utente esegue `./interpreter dir/prog.pcd` e il programma esegue `? thismodule`
- **THEN** stampa `<module prog>`

#### Scenario: nome da un'estensione corta
- **WHEN** l'utente esegue `./interpreter -c pp.pc` e il programma assegna `"a"` a un `var int i` alla riga 2
- **THEN** su stderr compare `pp:2: i: value a is not compatible with type int`

### Requirement: Misura e test liberano i moduli dopo ogni esecuzione

Con `--bench`/`-b` ogni iterazione della misura, e con `--test`/`-t` ogni esecuzione di un
p-code (singola o iterazione di una misura), SHALL terminare liberando tutti i moduli caricati:
il programma principale, i moduli importati e i moduli nativi. Ogni esecuzione SHALL quindi
ripartire con la cache dei moduli vuota, caricando ed eseguendo di nuovo programma e import.

#### Scenario: gli import si rieseguono a ogni iterazione
- **WHEN** l'utente esegue `./interpreter -b p.pcd` e `p` importa un modulo `a` che stampa `a`
- **THEN** `a` compare una volta per ogni iterazione della misura

#### Scenario: -t senza oggetti bloccati
- **WHEN** l'utente esegue `./interpreter -t -g` con `cnt10000000.pcd` e `fib.pcd` presenti
- **THEN** l'elenco degli oggetti bloccati a fine processo e' vuoto e nessun oggetto di `cnt10000000` o `fib` resta in memoria

### Requirement: Codice d'uscita di --test

Con `--test`/`-t` l'interprete SHALL uscire con codice 0 quando ogni esecuzione e misura di
p-code della sequenza e' riuscita, e con codice 1 quando almeno un p-code non si e' potuto
caricare (la sequenza continua) o quando un'esecuzione solleva un errore runtime. L'errore
runtime SHALL essere riportato una volta su stderr come `<modulo>:<riga>: <messaggio>` e
SHALL fermare la sequenza, senza terminare il processo in modo anomalo.

#### Scenario: sequenza riuscita
- **WHEN** l'utente esegue `./interpreter -t` con `cnt10000000.pcd` e `fib.pcd` validi nella directory corrente
- **THEN** il codice di uscita e' 0

#### Scenario: p-code mancanti
- **WHEN** l'utente esegue `./interpreter -t` in una directory senza `cnt10000000.pcd` ne' `fib.pcd`
- **THEN** su stderr compare `cannot open p-code file:` per ciascuno, le prove C++ vengono eseguite e il codice di uscita e' 1

#### Scenario: errore runtime
- **WHEN** l'utente esegue `./interpreter -t` e `cnt10000000.pcd` fallisce a runtime alla riga 2
- **THEN** su stderr compare una riga `cnt10000000:2: <messaggio>`, la sequenza si ferma e il codice di uscita e' 1

### Requirement: I messaggi sulle opzioni dell'interprete sono in inglese
Un errore nella riga di comando dell'interprete SHALL essere segnalato su stderr, prima delle
istruzioni d'uso, con uno dei messaggi `unknown option: <opzione>`,
`option <opzione> requires a value`, `option <opzione> does not take a value: <value>`, gli stessi
del compilatore. Le istruzioni d'uso e gli altri messaggi dell'interprete non cambiano.

#### Scenario: opzione sconosciuta
- **WHEN** l'utente esegue `./interpreter -z fib.pcd`
- **THEN** su stderr compare `unknown option: -z` seguito dalle istruzioni d'uso, e il codice di uscita e' 1

#### Scenario: valore non accettato
- **WHEN** l'utente esegue `./interpreter -c=on fib.pcd`
- **THEN** su stderr compare `option -c does not take a value: on` e il codice di uscita e' 1

### Requirement: Opzione interattiva `--interactive` e `-i`

L'interprete SHALL riconoscere l'opzione interattiva con le grafie `--interactive` e `-i`, prima del percorso, senza valore. Con l'opzione e nessun percorso SHALL aprire
la sessione interattiva; con l'opzione e un percorso SHALL eseguire il programma e poi aprire la
sessione nel suo modulo. Le istruzioni d'uso SHALL elencare l'opzione.

#### Scenario: uso
- **WHEN** l'utente esegue `./interpreter --help`
- **THEN** le istruzioni d'uso riportano l'opzione con le grafie `--interactive` e `-i`

### Requirement: L'opzione interattiva con le altre opzioni

L'opzione interattiva SHALL combinarsi con `--typecheck`/`-c`, `--jit` e `--gc`. Con
`--bench`/`-b` SHALL essere un errore di command line, `-i and -b cannot be combined`, seguito dalle
istruzioni d'uso su stderr e dal codice di uscita 1.

#### Scenario: con il check di tipo
- **WHEN** lo standard input di `./interpreter -i -c` contiene `var int n := "a"`
- **THEN** su stderr compare l'errore del check di tipo e la sessione continua

#### Scenario: con la misura
- **WHEN** l'utente esegue `./interpreter -i -b fib.pcd`
- **THEN** su stderr compare `-i and -b cannot be combined` seguito dalle istruzioni d'uso, nulla viene eseguito e il codice di uscita e' 1

### Requirement: L'opzione dei test
L'interprete SHALL riconoscere l'opzione dei test con le grafie `--laws` e `-l`, prima del percorso, senza valore, e con l'opzione SHALL eseguire il programma nella
modalita' test (spec `law-tests`). Le istruzioni d'uso SHALL elencarla.

#### Scenario: opzione dei test
- **WHEN** viene eseguito `./interpreter -l prog.pcd` e `prog` ha un test che passa
- **THEN** il programma gira, su stderr compare `test: 1 passed, 0 failed` e il codice di uscita e' 0

#### Scenario: opzione dopo il percorso
- **WHEN** viene eseguito `./interpreter prog.pcd --laws`
- **THEN** i test non girano, e `--laws` e' un argomento del programma

### Requirement: Con quali opzioni si combina l'opzione dei test
L'opzione dei test SHALL combinarsi con `--typecheck`/`-c`, `--jit` e `--gc`. Con `--bench`/`-b` o
con `--interactive`/`-i` SHALL essere un errore di command line, `-l and -b cannot be combined` o
`-l and -i cannot be combined`, seguito dalle istruzioni d'uso, con codice di uscita 1.

#### Scenario: con il tipo-check
- **WHEN** viene eseguito `./interpreter -l -c prog.pcd`
- **THEN** il programma gira con il controllo di tipo acceso e i suoi test girano

#### Scenario: con la misura
- **WHEN** viene eseguito `./interpreter -l -b prog.pcd`
- **THEN** su stderr compare `-l and -b cannot be combined` seguito dalle istruzioni d'uso, e il codice di uscita e' 1

### Requirement: Gli argomenti dopo il programma sono del programma
Tutti gli argomenti dopo il percorso SHALL essere consegnati al programma senza essere interpretati, anche quando sono uguali a un'opzione dell'interprete o a `--`.

#### Scenario: opzione dell'interprete dopo il programma
- **WHEN** l'utente esegue `./interpreter -c prog.pcd -g -- x`
- **THEN** il programma gira con il check di tipo, senza rapporto del GC, e i suoi argomenti sono `-g`, `--` e `x`

### Requirement: Nota per gli argomenti non usati
Se ci sono argomenti e durante l'esecuzione nessun modulo ha importato `param`, l'interprete SHALL scrivere alla fine su stderr `note: <programma> does not import param: its arguments are ignored: <argomenti>`, senza cambiare il codice di uscita.

#### Scenario: opzione scritta nel posto sbagliato
- **WHEN** l'utente esegue `./interpreter fib.pcd -c` e `fib` non importa `param`
- **THEN** il programma gira, e su stderr compare `note: fib does not import param: its arguments are ignored: -c`
