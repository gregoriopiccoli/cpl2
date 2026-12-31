## MODIFIED Requirements

### Requirement: start lancia una chiamata in un thread
`start <chiamata>` SHALL eseguire in un thread una func, una proc o un metodo scritti in cpl2 e tornare senza aspettarne la fine. Il valore SHALL essere un `thread[T]` per una func con risultato `T`, un `thread` per una proc, un `channel[T]` per un generatore di `T`. Classi e built-in SHALL essere un errore, e cosi' un argomento `@x`.

#### Scenario: una func
- **WHEN** `f` e' `func int f(int n)` con `result := n * 2` e si esegue `var thread[int] t := start f(21)` e `? t.Result()`
- **THEN** stampa `42`

#### Scenario: un built-in
- **WHEN** si esegue `start At("a", "casa")`
- **THEN** c'e' un errore a runtime

#### Scenario: un generatore
- **WHEN** `conta(3)` e' un generatore che da' 1, 2, 3 e si esegue `for each int x in start conta(3)`
- **THEN** il ciclo riceve 1, 2, 3 e finisce

## ADDED Requirements

### Requirement: Un generatore che nessuno legge piu'
Un generatore lanciato con `start` SHALL fermarsi al prossimo `yield`, senza errori, quando il suo canale viene chiuso da altri o non e' piu' raggiungibile. Alla fine del programma quelli fermi su un canale pieno SHALL fermarsi allo stesso modo.

#### Scenario: Close di chi legge
- **WHEN** il principale legge due valori da `start conta(1000)` e chiama `Close()`
- **THEN** il programma finisce senza errori

#### Scenario: un generatore infinito
- **WHEN** `for each int x in start naturali() while x < 3` finisce e il programma arriva in fondo
- **THEN** il programma termina con codice 0
