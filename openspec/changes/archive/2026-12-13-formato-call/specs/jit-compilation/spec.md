## ADDED Requirements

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
