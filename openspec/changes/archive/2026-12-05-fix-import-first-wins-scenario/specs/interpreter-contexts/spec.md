## ADDED Requirements

### Requirement: Un nome gia' presente nello stesso contenitore non si dichiara di nuovo
Un contenitore SHALL rifiutare la dichiarazione di un nome gia' presente al suo livello, con
`var` o con il simbolo creato da `import`, con l'errore `name already in context` e senza
assegnargli una seconda posizione. Un nome uguale in un contenitore esterno (superlevel) NON
SHALL impedire la dichiarazione.

#### Scenario: ridichiarazione nello stesso livello
- **WHEN** un frame esegue `var int a` due volte
- **THEN** l'esecuzione fallisce con `name already in context`

#### Scenario: import di un nome gia' presente
- **WHEN** un modulo che ha gia' un simbolo `q1` esegue `import q1`
- **THEN** l'esecuzione fallisce con `name already in context`

#### Scenario: un nome del superlevel non impedisce la dichiarazione
- **WHEN** un frame di una func dichiara `var int x` e il modulo ha gia' un `x`
- **THEN** la dichiarazione riesce e il frame ha il suo `x`

## REMOVED Requirements

### Requirement: Dichiarare due volte lo stesso nome nello stesso contenitore e' un errore
**Reason**: lo scenario "import di un nome gia' presente (first-wins)" descriveva un import senza
errore, mai vero: il codice lancia `name already in context`, come dice anche
`interpreter-modules`. OpenSpec non permette di rinominare uno scenario in un MODIFIED, quindi il
requisito si sostituisce.
**Migration**: vale il requisito "Un nome gia' presente nello stesso contenitore non si dichiara
di nuovo", stesso contenuto con l'import come errore.
