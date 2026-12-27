## MODIFIED Requirements

### Requirement: Caricamento del modulo della classe

In lettura il modulo di una classe o di un enum SHALL essere trovato per nome completo: dalla
cache, fra i moduli nativi o dal file relativo alla cartella del programma principale o, se manca, alle altre cartelle di ricerca (spec `module-search`), qualunque modulo chiami `Retrieve`,
eseguendone il codice se non era caricato, anche quando e' un programma principale. Un
modulo che non si carica o una classe che non c'e' SHALL essere un errore `Retrieve:
<file>:<riga>: ...`.

#### Scenario: modulo non importato dal programma
- **WHEN** `scrivi` salva un'istanza di `m.point` e `leggi`, che non importa `m`, la rilegge
- **THEN** `Retrieve` carica `m` e restituisce un'istanza di `m.point`

#### Scenario: classe mancante
- **WHEN** il file contiene `i m.cerchio` e il modulo `m` non dichiara `cerchio`
- **THEN** `Retrieve` fallisce con un errore che finisce con `m.cerchio not found`

#### Scenario: Retrieve durante il caricamento di un modulo
- **WHEN** il codice di modulo di `geo/avvio` chiama `Retrieve` su un file che contiene `i geo.dati.punto`
- **THEN** il modulo caricato e' `geo/dati`, cercato dalla cartella del programma

#### Scenario: classe di una libreria
- **WHEN** il file contiene `i tui.Lista`, il programma non importa `tui` e `tui.pcd` c'e' solo in `lib/`
- **THEN** `Retrieve` carica `lib/tui.pcd` e restituisce un'istanza di `tui.Lista`
