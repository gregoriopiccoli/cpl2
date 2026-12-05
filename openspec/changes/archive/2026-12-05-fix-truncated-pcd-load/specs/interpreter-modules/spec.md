## MODIFIED Requirements

### Requirement: Caricamento del p-code del modulo

Prima di eseguirlo, l'interprete SHALL caricare il modulo come un qualsiasi file `.pcd`, con
l'intestazione e la terminazione richieste dal formato. Se il file non si può aprire, non è
p-code cpl2 o è incompleto, anche quando ha solo l'intestazione, l'interprete SHALL riportare
la diagnosi su stderr e SHALL considerare fallito il caricamento, senza eseguire il modulo e
senza lasciare oggetti del modulo scartato bloccati fino alla fine del processo.

#### Scenario: Modulo valido

- **WHEN** il percorso derivato dal nome esiste, è p-code cpl2 valido e termina con il p-code
  di fine programma
- **THEN** il caricamento riesce e il modulo può essere eseguito

#### Scenario: Modulo assente

- **WHEN** il percorso derivato dal nome non esiste
- **THEN** l'interprete segnala il percorso su stderr e il modulo non viene eseguito

#### Scenario: File che non è p-code cpl2

- **WHEN** il percorso esiste ma non ha l'intestazione del formato
- **THEN** l'interprete segnala che non è un file cpl2 compilato e il modulo non viene eseguito

#### Scenario: P-code incompleto

- **WHEN** il percorso esiste ed è p-code cpl2 ma non termina con il p-code di fine programma
- **THEN** l'interprete segnala che il file ha errori e il modulo non viene eseguito

#### Scenario: Modulo incompleto con costanti

- **WHEN** il programma `u` esegue `import mm` e `mm.pcd` contiene costanti ma non termina con
  il p-code di fine programma
- **THEN** su stderr compaiono `mm.pcd has errors!` e `u:1: import failed: mm`, lo standard
  output non contiene il report del GC e il codice di uscita è 1

#### Scenario: Modulo con la sola intestazione

- **WHEN** il programma esegue `import hh` e `hh.pcd` contiene solo la riga di intestazione
- **THEN** su stderr compaiono `hh.pcd has errors!` e l'errore di `import`, l'interprete non
  termina in modo anomalo e il codice di uscita è 1
