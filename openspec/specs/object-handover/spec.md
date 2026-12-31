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

### Requirement: Cio' che si spedisce in un canale si cede
`Send` SHALL cedere ogni oggetto modificabile raggiunto dal valore, con le regole di `start`; dopo, chi lo usa ancora, anche solo per leggerlo, SHALL avere un errore con la riga del `Send`. Il valore SHALL diventare di chi lo riceve.

#### Scenario: un array spedito
- **WHEN** alla riga 5 si esegue `c.Send(a)` e poi `? a.Len`
- **THEN** l'errore dice che il valore e' stato spedito alla riga 5

#### Scenario: un file
- **WHEN** un thread apre un file in lettura e lo spedisce
- **THEN** chi lo riceve legge le righe, e chi l'ha spedito ha un errore se lo usa

### Requirement: Un Send fallito non cede niente
Se `Send` da' un errore, il valore SHALL restare di chi lo spediva.

#### Scenario: canale chiuso
- **WHEN** `c.Send(a)` fallisce perche' il canale e' chiuso
- **THEN** dopo il `catch` `a.Append(1)` funziona

### Requirement: Un canale non si cede
Passare un canale a `start`, o spedirlo in un altro canale, SHALL lasciarlo utilizzabile da chi lo passa.

#### Scenario: chi lancia legge
- **WHEN** si esegue `start produci(c)` e poi `for each int x in c`
- **THEN** il ciclo riceve i valori prodotti dal thread

### Requirement: yield in un thread cede
In un generatore lanciato con `start`, `yield` SHALL cedere il valore come `Send`. Gli argomenti SHALL essere ceduti come per ogni `start`.

#### Scenario: un array usato dopo
- **WHEN** il corpo esegue `yield a` e poi `a.Append(1)`
- **THEN** con `start` chi legge riceve `a` e poi un errore che dice che il valore e' stato spedito alla riga di `yield`

#### Scenario: senza start
- **WHEN** lo stesso generatore si usa senza `start`
- **THEN** `a.Append(1)` funziona

### Requirement: Un valore const si legge insieme
Un valore congelato da `const` SHALL poter essere letto da piu' thread nello stesso momento: elementi, attributi, metodi puri, `Print`, `for each`.

#### Scenario: un'istanza
- **WHEN** `const punto P := punto(1, 2)` e quattro thread chiamano mille volte un metodo puro di `P` e ne leggono gli attributi
- **THEN** tutti ricevono gli stessi valori
