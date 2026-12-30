## ADDED Requirements

### Requirement: Import con i punti

`verify` SHALL risolvere `geo.base.x` dopo `import geo.base` come l'interprete, anche quando e' importato il modulo `geo`. Un nome che la cartella
non ha SHALL essere `name x of geo refuted`; uno scontro fra il modulo `geo` e un modulo della cartella SHALL essere `import <nome> refuted` con il
messaggio dell'interprete. Le liste di `reads` e `modifies` SHALL nominare i moduli come sono scritti nell'`import`.

#### Scenario: un modulo non importato
- **WHEN** una proc legge `geo.niente` dopo `import geo.base`
- **THEN** l'obbligo `name niente of geo` e' `refuted`

#### Scenario: lo scontro
- **WHEN** `geo` dichiara `v` e il programma importa `geo` e poi `geo.v`
- **THEN** `import geo.v` e' `refuted` con `error: import geo.v: module geo already has a name 'v'`

### Requirement: Due file con lo stesso nome completo

`verify` SHALL dare `import <nome> refuted` quando il nome completo e' gia' di un altro file, anche se il file nuovo era gia' stato letto con un altro
nome.

#### Scenario: file gia' letto
- **WHEN** un file di `--path p/geo` e' stato letto come `b`, un altro come `geo.b`, e il programma `p/main` importa `geo.b`
- **THEN** `import geo.b` e' `refuted`

