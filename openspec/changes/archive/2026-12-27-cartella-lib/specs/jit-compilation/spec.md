## MODIFIED Requirements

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
