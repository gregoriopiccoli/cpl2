## MODIFIED Requirements

### Requirement: Diagnostica e codice di uscita per un file non caricabile
Se il file derivato non puo' essere aperto, non e' un p-code compilato, oppure contiene
errori di compilazione o e' incompleto, anche quando ha solo l'intestazione, l'interprete SHALL
riportare la condizione su stderr identificando il percorso del file, SHALL NOT eseguire il
programma e SHALL terminare con codice di uscita 1. Tali diagnostiche SHALL NOT essere scritte
sullo standard output, che senza `--gc` SHALL restare vuoto.

#### Scenario: File inesistente
- **WHEN** l'utente esegue `./interpreter non_esiste`
- **THEN** su stderr compare un messaggio che indica che `non_esiste.pcd` non puo' essere aperto, non viene eseguito nulla e il codice di uscita e' 1

#### Scenario: File che non e' un p-code
- **WHEN** l'utente esegue `./interpreter primo.cpl`
- **THEN** su stderr compare un messaggio che indica che il file non e' un p-code compilato e il codice di uscita e' 1

#### Scenario: P-code con errori di compilazione
- **WHEN** l'utente esegue `./interpreter rotto.pcd`, prodotto da un sorgente con errori di sintassi
- **THEN** su stderr compare un messaggio che indica che il file ha errori, il programma non viene eseguito e il codice di uscita e' 1

#### Scenario: L'output del programma resta su stdout
- **WHEN** un p-code valido viene eseguito con successo e il programma stampa qualcosa
- **THEN** l'output del programma compare sullo standard output, non viene dirottato e non viene mescolato alle diagnostiche

#### Scenario: P-code incompleto con costanti
- **WHEN** l'utente esegue `./interpreter t.pcd`, dove `t.pcd` contiene costanti intere e stringa ma non termina con `PCODEEND`
- **THEN** su stderr compare `t.pcd has errors!`, lo standard output e' vuoto (nessun report del GC) e il codice di uscita e' 1

#### Scenario: P-code con la sola intestazione
- **WHEN** l'utente esegue `./interpreter h.pcd`, dove `h.pcd` contiene solo la riga di intestazione, con o senza a capo finale
- **THEN** su stderr compare `h.pcd has errors!`, l'interprete non termina in modo anomalo e il codice di uscita e' 1
