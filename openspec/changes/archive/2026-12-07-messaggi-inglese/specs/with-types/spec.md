# Spec Delta

## MODIFIED Requirements

### Requirement: Un tipo con with unisce un tipo base e un predicato
La scrittura `<tipo> with <predicato>` e `<tipo> not with <predicato>` SHALL produrre un valore
tipo usabile in ogni posizione che accetta un tipo (variabile, parametro, risultato, elemento di
contenitore, alias, operando di `is`). Il predicato SHALL essere un'espressione booleana in cui
`this` e' il valore controllato.

#### Scenario: dichiarazione di un alias con with
- **WHEN** il programma esegue `type int with this>0 positivo` e poi `? positivo`
- **THEN** stampa `int with(...)`

#### Scenario: uso in una variabile
- **WHEN** con `--typecheck` il programma esegue `var int with this>0 x := 5` e poi `? x`
- **THEN** stampa `5`

#### Scenario: valore rifiutato
- **WHEN** con `--typecheck` il programma esegue `var int with this>0 x := -1`
- **THEN** l'esecuzione fallisce con `x: value -1 is not compatible with type int with(...)`
