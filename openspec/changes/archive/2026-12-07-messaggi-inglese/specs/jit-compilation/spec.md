# Spec Delta

## MODIFIED Requirements

### Requirement: Né p-code né sorgente

Con `--jit`, se mancano sia `<nome>.pcd` sia `<nome>.cpl` il caricamento SHALL fallire con
`cannot open p-code file: <nome>.pcd (nor <nome>.cpl)` su stderr, senza lanciare il compilatore.

#### Scenario: programma assente
- **WHEN** l'utente esegue `./interpreter --jit manca` e non esistono né `manca.pcd` né `manca.cpl`
- **THEN** su stderr compare `cannot open p-code file: manca.pcd (nor manca.cpl)` e il codice di uscita è 1

### Requirement: Il compilatore è quello accanto all'interprete

L'interprete SHALL lanciare l'eseguibile `compiler` (`compiler.exe` su Windows) della directory
del percorso con cui l'interprete è stato invocato, o della directory corrente se è stato invocato
senza directory, passandogli il percorso del sorgente. Se l'eseguibile non esiste SHALL fallire
con `jit: compiler not found: <percorso>` e codice di uscita 1.

#### Scenario: compilatore accanto all'interprete
- **WHEN** l'interprete è in `bin/` e l'utente esegue `bin/interpreter --jit fib` da un'altra directory
- **THEN** la compilazione usa `bin/compiler`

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
