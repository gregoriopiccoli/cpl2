## ADDED Requirements

### Requirement: verify segue il modo di uno Zip

`verify` SHALL conoscere il modo di uno `zip.Zip` creato nella funzione e dare un obbligo `pre of Zip.<metodo>` per ogni metodo che richiede un archivio aperto in lettura o in scrittura. Dopo il metodo `Open` il modo SHALL dipendere dal risultato; il codice sconosciuto SHALL farlo dimenticare.

#### Scenario: Extract su un archivio chiuso
- **WHEN** una proc esegue `var zip.Zip z := zip.Zip()` e poi `z.Extract("out")`
- **THEN** `pre of Zip.Extract` e' `refuted`

#### Scenario: risultato controllato
- **WHEN** `z.Extract("out")` e' nel ramo di `if z.Open("a.zip")`
- **THEN** `pre of Zip.Extract` e' `proved`

### Requirement: verify e il for each su uno Zip

Un `for each` su uno `Zip` SHALL essere ammesso, con un valore di tipo `file.MemFile` mai `nil` e una chiave `str` mai `nil`. SHALL richiedere un archivio aperto in lettura.

#### Scenario: archivio in lettura
- **WHEN** il ciclo e' su uno `zip.Zip.Readable` ricevuto come parametro e il corpo non lo chiude
- **THEN** l'obbligo `for each` e' `proved`
