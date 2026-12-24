## ADDED Requirements

### Requirement: Nome completo del modulo nel file

`Save` SHALL scrivere istanze e valori di enum con il nome completo del modulo che li dichiara, qualunque sia il modulo che
chiama `Save` e il nome con cui ha importato quello della classe.

#### Scenario: salvata da un modulo in una sottocartella
- **WHEN** `geo/salva` contiene `import dati` e salva un'istanza di `dati.punto`
- **THEN** la riga dell'istanza e' `i geo.dati.punto`, e un altro programma della stessa cartella, che non importa `geo.salva`, la rilegge

### Requirement: Nomi corti nei file gia' scritti

Quando il nome di modulo letto da `Retrieve` non si trova dalla cartella del programma, `Retrieve` SHALL usare il modulo gia' caricato
il cui nome completo finisce con un punto seguito da quel nome, se e' uno solo. Se sono piu' d'uno SHALL essere un errore che li
nomina.

#### Scenario: nome corto riconosciuto
- **WHEN** il file contiene `i dati.punto`, accanto al programma non c'e' un modulo `dati` e il programma ha importato `geo.dati`
- **THEN** `Retrieve` restituisce un'istanza di `geo.dati.punto`

#### Scenario: nome corto ambiguo
- **WHEN** il file contiene `i dati.punto` e il programma ha importato `a.dati` e `b.dati`
- **THEN** `Retrieve` fallisce con un errore che nomina `a.dati` e `b.dati`

## MODIFIED Requirements

### Requirement: Caricamento del modulo della classe

In lettura il modulo di una classe o di un enum SHALL essere trovato per nome completo: dalla
cache, fra i moduli nativi o dal file relativo alla cartella del programma principale, qualunque modulo chiami `Retrieve`,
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
