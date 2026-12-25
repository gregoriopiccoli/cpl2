## MODIFIED Requirements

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
