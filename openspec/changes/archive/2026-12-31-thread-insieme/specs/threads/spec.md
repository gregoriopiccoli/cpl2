## REMOVED Requirements

### Requirement: Un thread alla volta esegue p-code
**Reason**: i thread girano insieme.
**Migration**: nessuna modifica ai programmi, tranne quelli che contavano sull'ordine di thread che non si aspettano: usare `Join`, `own` o un canale.

## ADDED Requirements

### Requirement: I thread girano insieme
I thread SHALL eseguire codice cpl2 nello stesso momento, usando piu' core quando ci sono. Fra le istruzioni di due thread che non si aspettano con `Join`, `Result`, `own` o un canale l'ordine SHALL NOT essere garantito. Quello che un thread ha fatto prima di finire, di lasciare un `own` o di spedire un valore SHALL essere visibile a chi aspetta quel fatto.

#### Scenario: due calcoli
- **WHEN** quattro thread fanno ognuno un calcolo lungo che usa solo variabili locali, su una macchina con almeno quattro core
- **THEN** il programma finisce in molto meno della somma dei quattro tempi

#### Scenario: due pipe
- **WHEN** due thread leggono ognuno la pipe di un programma, e il secondo programma scrive prima
- **THEN** la riga del secondo si legge senza aspettare il primo

### Requirement: Un errore del programma non rompe l'interprete
Qualunque uso di variabili e oggetti da piu' thread SHALL dare un risultato o un errore di cpl2, mai la fine improvvisa dell'interprete.

#### Scenario: un oggetto ceduto
- **WHEN** un thread modifica l'array che ha ricevuto mentre chi l'ha ceduto continua a leggerlo
- **THEN** chi l'ha ceduto ha l'errore `the value was handed over to a thread at ...`

### Requirement: Le stampe di piu' thread
Il testo scritto da un `?` o da un `??` SHALL uscire intero, senza pezzi di altri thread in mezzo.

#### Scenario: due thread che stampano
- **WHEN** due thread eseguono mille volte `? "aaaa", "bbbb"`
- **THEN** ogni riga dell'uscita e' `aaaabbbb`
