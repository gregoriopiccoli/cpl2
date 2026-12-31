# channels Specification

## Purpose
I canali: code di al massimo n valori con cui i thread si passano gli oggetti, che cambiano proprietario a ogni passaggio.

## Requirements

### Requirement: Creare un canale
`channel[T](n)` SHALL creare un canale di elementi `T` con al massimo `n` valori in attesa. `n` SHALL essere un `int` almeno 1. `channel` SHALL non essere una parola riservata.

#### Scenario: capienza zero
- **WHEN** si esegue `channel[int](0)`
- **THEN** c'e' un errore che dice che la capienza deve essere almeno 1

#### Scenario: un nome del programma
- **WHEN** un programma dichiara `var int channel := 3` e stampa `channel`
- **THEN** stampa `3`

### Requirement: Send mette in coda
`Send(v)` SHALL mettere `v` in fondo al canale e, se e' pieno, SHALL aspettare che si liberi un posto. I valori SHALL uscire nell'ordine in cui sono entrati.

#### Scenario: canale pieno
- **WHEN** un thread spedisce 1, 2, 3 in un `channel[int](1)` e il principale li legge con `for each`
- **THEN** il principale riceve 1, 2, 3 in quest'ordine

### Requirement: Leggere un canale
`Next()` SHALL dare il primo valore, aspettando se il canale e' vuoto e aperto. Un canale chiuso e vuoto SHALL essere finito: `for each` termina, `Eof()` e' `true` e `Next()` e' un errore. Ogni valore SHALL arrivare a un solo lettore.

#### Scenario: due lettori
- **WHEN** due thread scorrono con `for each` un canale in cui passano i numeri da 1 a 100
- **THEN** ogni numero arriva a uno solo dei due, e tutti e due i cicli finiscono dopo la chiusura

#### Scenario: Next su un canale finito
- **WHEN** si chiama `Next()` su un canale chiuso e vuoto
- **THEN** l'errore e' `Next: the channel is closed`

### Requirement: Eof tiene da parte l'elemento
`Eof()` SHALL aspettare finche' c'e' un valore o il canale e' finito. Se risponde `false`, quel valore SHALL essere del thread che ha chiesto, e il suo prossimo `Next()` SHALL darlo. Se il thread finisce senza prenderlo, il valore SHALL tornare in testa al canale.

#### Scenario: due lettori a mano
- **WHEN** due thread eseguono `while not c.Eof()` con `c.Next()` nel corpo
- **THEN** nessun `Next()` da' errore e nessun valore si perde

### Requirement: Chiudere un canale
Dopo `Close()`, chiamato da qualunque thread, `Send` SHALL essere un errore, anche per chi stava aspettando posto; i valori gia' dentro SHALL restare leggibili. Chiudere di nuovo SHALL non fare niente.

#### Scenario: chi legge smette prima
- **WHEN** un thread aspetta in `Send` su un canale pieno e il principale chiama `Close()`
- **THEN** nel thread c'e' l'errore `Send: the channel is closed`, e il valore che stava spedendo resta suo

### Requirement: Tipi di un canale
Un valore spedito SHALL adattarsi al tipo dell'elemento come in un `array[T]`, e con `-c` SHALL essere controllato. `channel[S]` SHALL essere un sottotipo di `channel[T]` quando `S` lo e' di `T`, e un canale SHALL valere come `Iterable[T]`.

#### Scenario: un int in un canale di float
- **WHEN** si esegue `c.Send(1)` su un `channel[float]`
- **THEN** chi legge riceve `1.0`

#### Scenario: tipo sbagliato
- **WHEN** con `-c` si esegue `c.Send("x")` su un `channel[int]`
- **THEN** l'errore e' `channel[int]: value x is not compatible with type int`

### Requirement: Un canale non si copia
`Clone()` di un contenitore SHALL condividere i canali che contiene, `const` SHALL non impedire di spedire e leggere, e `Save` SHALL rifiutare un canale.

#### Scenario: un canale costante
- **WHEN** il modulo dichiara `const channel[int]! C := channel[int](10)` e un thread esegue `C.Send(1)`
- **THEN** il principale legge `1` da `C`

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
