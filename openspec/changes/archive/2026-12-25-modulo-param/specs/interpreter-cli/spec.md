## REMOVED Requirements

### Requirement: Le opzioni non contano come percorsi
**Reason**: dopo il nome del programma gli argomenti sono suoi.
**Migration**: scrivere le opzioni dell'interprete prima del programma: `./interpreter -c prog`.

## ADDED Requirements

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

## MODIFIED Requirements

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

### Requirement: Opzione interattiva `--interactive` e `-i`

L'interprete SHALL riconoscere l'opzione interattiva con le grafie `--interactive` e `-i`, prima del percorso, senza valore. Con l'opzione e nessun percorso SHALL aprire
la sessione interattiva; con l'opzione e un percorso SHALL eseguire il programma e poi aprire la
sessione nel suo modulo. Le istruzioni d'uso SHALL elencare l'opzione.

#### Scenario: uso
- **WHEN** l'utente esegue `./interpreter --help`
- **THEN** le istruzioni d'uso riportano l'opzione con le grafie `--interactive` e `-i`

### Requirement: L'opzione dei test
L'interprete SHALL riconoscere l'opzione dei test con le grafie `--laws` e `-l`, prima del percorso, senza valore, e con l'opzione SHALL eseguire il programma nella
modalita' test (spec `law-tests`). Le istruzioni d'uso SHALL elencarla.

#### Scenario: opzione dei test
- **WHEN** viene eseguito `./interpreter -l prog.pcd` e `prog` ha un test che passa
- **THEN** il programma gira, su stderr compare `test: 1 passed, 0 failed` e il codice di uscita e' 0

#### Scenario: opzione dopo il percorso
- **WHEN** viene eseguito `./interpreter prog.pcd --laws`
- **THEN** i test non girano, e `--laws` e' un argomento del programma
