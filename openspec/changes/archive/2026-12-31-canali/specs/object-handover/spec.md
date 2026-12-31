## ADDED Requirements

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
