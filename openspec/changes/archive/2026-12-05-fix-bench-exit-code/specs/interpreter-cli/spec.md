## MODIFIED Requirements

### Requirement: Esito del caricamento in modalita' bench
In modalita' bench il codice di uscita SHALL dipendere dal caricamento del file e non
dalla misura: se il file e' caricabile l'interprete esegue la misura e termina con codice
0, se non e' caricabile SHALL riportare su stderr, una volta sola, la stessa diagnostica della
modalita' normale, nominando il percorso derivato, SHALL NOT eseguire alcuna misura e SHALL
terminare con codice di uscita 1.

#### Scenario: File inesistente
- **WHEN** l'utente esegue `./interpreter -b non_esiste`
- **THEN** su stderr compare il messaggio che indica che `non_esiste.pcd` non puo' essere aperto, non viene prodotta alcuna tabella di misura e il codice di uscita e' 1

#### Scenario: File che non e' un p-code
- **WHEN** l'utente esegue `./interpreter -b primo.cpl`
- **THEN** su stderr compare il messaggio che indica che il file non e' un p-code compilato, non viene prodotta alcuna tabella di misura e il codice di uscita e' 1

#### Scenario: File caricabile
- **WHEN** l'utente esegue `./interpreter -b primo.pcd` e il file e' un p-code valido
- **THEN** su stdout compare la tabella di misura e il codice di uscita e' 0

#### Scenario: La diagnostica non finisce su stdout
- **WHEN** l'utente esegue `./interpreter -b non_esiste` e ridirige stderr su `/dev/null`
- **THEN** lo standard output non contiene la diagnostica e non contiene alcuna tabella di misura

#### Scenario: La diagnostica compare una volta sola
- **WHEN** l'utente esegue `./interpreter -b non_esiste`
- **THEN** su stderr il messaggio che indica che `non_esiste.pcd` non puo' essere aperto compare esattamente una volta
