# Spec Delta

## MODIFIED Requirements

### Requirement: Opzione sconosciuta in command line
Se la command line contiene un'opzione che il compilatore non dichiara, il compilatore SHALL
segnalarla su stderr nominandola, SHALL NOT tradurre alcun sorgente e SHALL terminare con
codice di uscita 1. Questa condizione e' diversa da un sorgente che non puo' essere aperto:
un'opzione sconosciuta riguarda tutta l'invocazione, quindi gli altri sorgenti non vengono
tradotti.

#### Scenario: Opzione sconosciuta corta
- **WHEN** l'utente esegue `compiler -x fib.cpl`
- **THEN** su stderr compare un messaggio che nomina `-x` come opzione sconosciuta, non viene prodotto alcun p-code e il codice di uscita e' 1

#### Scenario: Opzione sconosciuta lunga
- **WHEN** l'utente esegue `compiler --verbose fib.cpl`
- **THEN** su stderr compare un messaggio che nomina `--verbose` come opzione sconosciuta, non viene prodotto alcun p-code e il codice di uscita e' 1

#### Scenario: Argomento che sembrava un sorgente
- **WHEN** l'utente esegue `compiler -h fib.cpl`
- **THEN** il compilatore non tenta di aprire il file di nome `-h`, segnala `-h` come opzione sconosciuta e termina con codice di uscita 1

#### Scenario: L'opzione sconosciuta interrompe gli altri sorgenti
- **WHEN** l'utente esegue `compiler a.cpl -x b.cpl` e `a.cpl` e `b.cpl` esistono
- **THEN** il compilatore segnala `-x` come opzione sconosciuta, non produce ne' `a.pcd` ne' `b.pcd` e termina con codice di uscita 1

#### Scenario: La segnalazione non finisce su stdout
- **WHEN** l'utente esegue `compiler -x fib.cpl` ridirigendo stderr su `/dev/null`
- **THEN** lo standard output non contiene la segnalazione dell'opzione sconosciuta

#### Scenario: Le opzioni dichiarate non sono ancora accettate dal compilatore
- **WHEN** l'utente esegue `compiler --bench fib.cpl`
- **THEN** il compilatore segnala `--bench` come opzione sconosciuta, perche' l'opzione di misura appartiene all'interprete e il compilatore dichiara solo `--repl`

### Requirement: Codice di uscita pari al totale degli errori
Senza l'opzione `--repl`, il codice di uscita del compilatore SHALL essere il numero totale di
errori di compilazione riscontrati, sommato su tutti i file elaborati. Con `--repl` vale il
requisito sull'opzione `--repl`.

#### Scenario: Nessun errore
- **WHEN** tutti i sorgenti indicati compilano senza errori
- **THEN** il compilatore termina con codice di uscita 0

#### Scenario: Errori su piu' file
- **WHEN** due sorgenti indicati producono rispettivamente 1 e 2 errori di sintassi
- **THEN** il compilatore termina con codice di uscita 3 e produce comunque i due file p-code

## ADDED Requirements

### Requirement: Opzione `--repl` per i pezzi della sessione interattiva

Il compilatore SHALL riconoscere l'opzione `--repl`, senza grafia corta e senza valore. Con
`--repl` SHALL terminare con codice di uscita 0 se non ci sono errori e con 1 se ce n'e' almeno uno,
stampando le diagnostiche come senza l'opzione. L'opzione SHALL NOT cambiare il p-code prodotto.

#### Scenario: errore vero
- **WHEN** lo standard input di `compiler --repl` contiene `var int y = 3`
- **THEN** su stderr compare l'errore di sintassi e il codice di uscita e' 1

#### Scenario: pezzo completo
- **WHEN** lo standard input di `compiler --repl` contiene `? 1`
- **THEN** stderr e' vuoto, lo standard output e' lo stesso p-code di `compiler` senza opzioni e il codice di uscita e' 0

### Requirement: Con `--repl` un pezzo incompleto e' segnalato dal codice di uscita

Con `--repl`, quando l'input finisce mentre un blocco o una parentesi sono ancora aperti e l'unico
errore e' quello alla fine dell'input, il compilatore SHALL NOT stampare alcuna diagnostica e SHALL
terminare con codice di uscita 2.

#### Scenario: blocco aperto
- **WHEN** l'utente esegue `compiler --repl` con lo standard input che contiene solo `if true`
- **THEN** stderr e' vuoto e il codice di uscita e' 2

#### Scenario: parentesi aperta
- **WHEN** lo standard input di `compiler --repl` contiene solo `? (1 +`
- **THEN** stderr e' vuoto e il codice di uscita e' 2

