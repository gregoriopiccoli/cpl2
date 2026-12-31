# object-handover Specification

## Purpose
Una regola sola per gli oggetti che passano da un thread all'altro: quello che si puo' modificare si cede, e chi lo usa ancora riceve un errore che dice dove e' stato ceduto.

## Requirements

### Requirement: Gli argomenti di start si cedono
`start` SHALL cedere al thread ogni oggetto modificabile raggiunto dagli argomenti, dai default e dall'istanza di un metodo: array, dict, tuple, istanze, file, pipe, socket, zip. I valori che non si possono modificare, compresi quelli congelati da `const`, SHALL restare utilizzabili da tutti. Il risultato SHALL essere ceduto a chi riceve `Result()`.

#### Scenario: un array
- **WHEN** alla riga 4 si esegue `start f(a)` e poi `? a.Len`
- **THEN** c'e' un errore che dice che il valore e' stato ceduto alla riga 4

#### Scenario: una copia
- **WHEN** si esegue `start f(a.Clone())` e poi `? a.Len`
- **THEN** stampa la lunghezza di `a`

#### Scenario: una costante
- **WHEN** `const array[int] a := [1, 2]` si passa a due thread
- **THEN** tutti e due lo leggono

### Requirement: Si cede l'oggetto, non la variabile
Dopo la cessione ogni nome che indicava l'oggetto, o uno raggiunto da lui, SHALL dare un errore quando lo si usa. Assegnare un valore nuovo alla variabile SHALL renderla di nuovo utilizzabile.

#### Scenario: un altro nome
- **WHEN** `b := a`, `start f(a)` e poi `? b[0]`
- **THEN** c'e' l'errore di un oggetto ceduto

#### Scenario: un oggetto raggiunto
- **WHEN** `ordine.cliente` e' anche in `clienti[0]` e si esegue `start stampa(ordine)`
- **THEN** `clienti[0].nome` da' l'errore di un oggetto ceduto

#### Scenario: un valore nuovo
- **WHEN** dopo `start f(a)` si esegue `a := []` e `? a.Len`
- **THEN** stampa `0`

### Requirement: Cio' che non si puo' cedere
Un oggetto con osservatori collegati e un generatore gia' iniziato SHALL essere un errore allo `start`, e in quel caso nessun oggetto SHALL essere stato ceduto.

#### Scenario: un osservatore
- **WHEN** un'istanza osservata si passa a `start`
- **THEN** c'e' un errore sulla riga dello `start` e l'istanza resta utilizzabile

### Requirement: File e canali hanno un thread proprietario
Un file, una pipe, un socket, uno zip o un generatore SHALL essere utilizzabile solo dal thread che l'ha creato o a cui e' stato ceduto, anche quando lo si raggiunge da una costante.

#### Scenario: una costante
- **WHEN** `const file.File F := file.File()` e' del modulo e un thread chiama `F.Open("a.txt")`
- **THEN** c'e' un errore che dice che il file e' di un altro thread
