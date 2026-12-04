# Spec Delta

## ADDED Requirements

### Requirement: Opzione di tipo-check `--typecheck` e `-c`
L'interprete SHALL riconoscere l'opzione di tipo-check con le due grafie `--typecheck` e `-c`,
in qualunque posizione della command line, come opzione senza valore. Quando l'opzione e'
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
- **THEN** l'interprete riconosce `-c` anche dopo il percorso e lo esegue con il check attivato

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
