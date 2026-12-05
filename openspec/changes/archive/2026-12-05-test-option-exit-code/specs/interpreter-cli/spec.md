## ADDED Requirements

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
