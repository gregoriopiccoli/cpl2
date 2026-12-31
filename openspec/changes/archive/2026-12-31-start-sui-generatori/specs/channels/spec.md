## ADDED Requirements

### Requirement: Il canale di un generatore
Il canale dato da `start` su un generatore SHALL contenere al massimo 100 valori in attesa, SHALL ricevere i valori di `yield` nell'ordine e SHALL chiudersi quando il corpo finisce.

#### Scenario: una catena
- **WHEN** `doppi(Iterable[int]! x)` da' il doppio di ogni valore e si scorre `start doppi(start conta(3))`
- **THEN** si ricevono 2, 4, 6

### Requirement: Un errore del corpo arriva a chi legge
Se il corpo si ferma per un errore, chi legge SHALL ricevere prima i valori gia' prodotti e poi quell'errore, con il modulo e la riga del corpo. Se nessuno ha mai letto dal canale ne' l'ha chiuso, SHALL essere scritto alla fine del programma come quello di un thread; se chi leggeva si e' fermato prima, SHALL essere ignorato.

#### Scenario: errore dopo due valori
- **WHEN** il corpo da' 1 e 2 e alla riga 5 esegue `raise(1, "ko")`
- **THEN** `for each` riceve 1 e 2 e poi ha l'errore `ko` della riga 5

#### Scenario: chi legge si ferma prima dell'errore
- **WHEN** dallo stesso generatore si legge solo il primo valore
- **THEN** il programma finisce senza errori

#### Scenario: nessuno legge
- **WHEN** si esegue solo `start g()`
- **THEN** alla fine del programma l'errore e' su stderr e il codice d'uscita e' 1
