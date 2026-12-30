## MODIFIED Requirements

### Requirement: Il simbolo di un modulo interno e' local

Il simbolo che `import` crea per un modulo interno SHALL essere un nome `local` di chi importa: usabile con il nome nudo, non
raggiungibile con il punto, con `from` ne' elencato da `Dict`. Dentro una cartella (`geo.base`) SHALL raggiungerlo solo il codice di chi l'ha
importato.

#### Scenario: accesso dalla facciata
- **WHEN** `geo` contiene `import geo.base`, con `geo/base` interno, e `main` esegue `import geo` e alla riga 2 `? geo.geo.base`
- **THEN** su stderr compare `main:2: base is local to module geo`

#### Scenario: from dalla facciata
- **WHEN** con gli stessi moduli `main` esegue `from geo import base`
- **THEN** l'errore e' `from geo: name 'base' not found`

### Requirement: Esporre nomi di un modulo interno

I nomi presi con `from` da un modulo interno e i `type` che ne nominano le classi SHALL essere nomi pubblici di chi li dichiara. Le
istanze delle classi interne SHALL potersi restituire e usare fuori dal gruppo.

#### Scenario: func e classe esposte
- **WHEN** `geo` contiene `from geo.base import calcola`, `import geo.base`, `type geo.base.punto punto` e una func `nuovo` che restituisce `geo.base.punto()`, e `main` esegue `? geo.calcola(4)`, `var geo.punto p := geo.nuovo()`, `? p`
- **THEN** stampa `8` e poi `<instance of geo.base.punto>`, senza errori
