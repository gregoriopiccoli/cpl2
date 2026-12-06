## MODIFIED Requirements

### Requirement: Una compilazione fallita ferma il caricamento

Se il compilatore termina con un codice diverso da 0, l'interprete SHALL scrivere su stderr, dopo
la diagnostica del compilatore, `jit: compilazione di <sorgente> fallita` e SHALL NOT eseguire il
p-code: il programma principale termina con codice di uscita 1, un `import` fallisce.

#### Scenario: errore di sintassi nel programma
- **WHEN** `fib.cpl` contiene un errore di sintassi alla riga 3 ed è più recente di `fib.pcd`, e l'utente esegue `./interpreter --jit fib`
- **THEN** su stderr compaiono una riga che inizia con `fib.cpl:3:` e contiene `syntax error`, e poi `jit: compilazione di fib.cpl fallita`; non viene eseguito niente e il codice di uscita è 1

#### Scenario: errore in un modulo importato
- **WHEN** il programma importa `q1` e `q1.cpl`, più recente di `q1.pcd`, non compila
- **THEN** su stderr compare `jit: compilazione di q1.cpl fallita` e l'esecuzione fallisce con `import failed: q1`
