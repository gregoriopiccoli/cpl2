## ADDED Requirements

### Requirement: Ciclo sulle righe di un file

`for each` SHALL accettare un `File`, un `MemFile` e un `Pipe` aperti in lettura, dando le righe che restano come `Read()`.

#### Scenario: un file
- **WHEN** un file ha le righe `a` e `b`, e il programma lo apre e lo scorre con `for each str! r in f`
- **THEN** il corpo gira due volte, con `a` e `b`, e il file resta aperto

#### Scenario: un file chiuso
- **WHEN** si scorre un `File` chiuso
- **THEN** e' l'errore che dice che il file non e' aperto in lettura

## MODIFIED Requirements

### Requirement: Solo collezioni iterabili

Un valore che non è un array, un dizionario, una tupla, un'enum, un generatore, uno `zip.Zip`, un `File`, un `MemFile`, un `Pipe` o
un'istanza di una classe che dichiara `Iterable` SHALL interrompere il programma con un errore a runtime prima della prima iterazione.

#### Scenario: Ciclo su un intero

- **WHEN** viene eseguito `for each i in 5`
- **THEN** il corpo non viene eseguito e il programma si interrompe con un messaggio d'errore

#### Scenario: Ciclo su una stringa

- **WHEN** viene eseguito `for each c in 'abc'`
- **THEN** il corpo non viene eseguito e il programma si interrompe con un messaggio d'errore
