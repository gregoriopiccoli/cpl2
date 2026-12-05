## ADDED Requirements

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
