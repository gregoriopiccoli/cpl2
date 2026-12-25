## ADDED Requirements

### Requirement: var default nei corpi tradotti
Un corpo `native auto` che dichiara `var default` SHALL essere traducibile e SHALL dare gli stessi risultati del corpo cpl2, con un contenitore nuovo a ogni esecuzione della
dichiarazione.

#### Scenario: conteggio e lista
- **WHEN** una func `native auto` dichiara `var default int n` e `var default array[int] a`, li riempie in un ciclo e viene chiamata due volte
- **THEN** le due chiamate danno lo stesso risultato, con la libreria e con `--no-native`
