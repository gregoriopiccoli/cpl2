## MODIFIED Requirements

### Requirement: At restituisce la posizione dell'occorrenza

`At(find, source, occurrence:=1)` SHALL restituire l'indice 0-based, in caratteri UTF-8,
dell'inizio della `occurrence`-esima presenza di `find` in `source`, contando anche le
occorrenze sovrapposte, e `-1` se non esiste. `occurrence` vale `1` quando è assente.

#### Scenario: prima occorrenza
- **WHEN** il programma esegue `? At("a","casa")`
- **THEN** stampa `1`

#### Scenario: seconda occorrenza
- **WHEN** il programma esegue `? At("a","casa",2)`
- **THEN** stampa `3`

#### Scenario: occorrenza oltre la fine
- **WHEN** il programma esegue `? At("a","casa",3)`
- **THEN** stampa `-1`

#### Scenario: occorrenze sovrapposte
- **WHEN** il programma esegue `? At("aa","aaaa",2)`
- **THEN** stampa `1`

#### Scenario: stringa vuota
- **WHEN** il programma esegue `? At("a","")`
- **THEN** stampa `-1`

#### Scenario: nessuna occorrenza
- **WHEN** il programma esegue `? At("z","casa")`
- **THEN** stampa `-1`

#### Scenario: indice in caratteri
- **WHEN** il programma esegue `? At("a","città casa")`
- **THEN** stampa `7`, non l'indice in byte `8`

### Requirement: RAt restituisce l'occorrenza cercando dalla fine

`RAt(find, source, occurrence:=1)` SHALL restituire l'indice 0-based, in caratteri UTF-8,
dell'inizio della `occurrence`-esima presenza di `find` in `source`, cercando da destra e contando anche le
occorrenze sovrapposte, e `-1` se non esiste. `occurrence` vale `1` quando è assente.

#### Scenario: ultima occorrenza
- **WHEN** il programma esegue `? RAt("a","casa")`
- **THEN** stampa `3`

#### Scenario: penultima occorrenza
- **WHEN** il programma esegue `? RAt("a","casa",2)`
- **THEN** stampa `1`

#### Scenario: occorrenze sovrapposte
- **WHEN** il programma esegue `? RAt("aa","aaaa",2)`
- **THEN** stampa `1`

#### Scenario: stringa vuota
- **WHEN** il programma esegue `? RAt("a","")`
- **THEN** stampa `-1`

#### Scenario: nessuna occorrenza
- **WHEN** il programma esegue `? RAt("z","casa")`
- **THEN** stampa `-1`

#### Scenario: indice in caratteri
- **WHEN** il programma esegue `? RAt("a","città casa")`
- **THEN** stampa `9`, non l'indice in byte `10`

### Requirement: At e RAt rifiutano find vuota e occorrenza non positiva

`At` e `RAt` SHALL fallire con un errore runtime quando `find` è la stringa vuota o quando
`occurrence` è minore di `1`, e con `<nome>: stringa UTF-8 non valida` quando `find` o `source`
non sono UTF-8 valido.

#### Scenario: find vuota
- **WHEN** il programma esegue `At("","casa")`
- **THEN** l'esecuzione fallisce con `At: find non puo' essere vuota`

#### Scenario: occorrenza zero
- **WHEN** il programma esegue `At("a","casa",0)`
- **THEN** l'esecuzione fallisce con `At: occurrence deve essere >= 1`

#### Scenario: occorrenza negativa
- **WHEN** il programma esegue `RAt("a","casa",-1)`
- **THEN** l'esecuzione fallisce con `RAt: occurrence deve essere >= 1`

#### Scenario: UTF-8 non valido
- **WHEN** `source` contiene un byte che non forma un carattere UTF-8 valido e il programma esegue `At("a", source)`
- **THEN** l'esecuzione fallisce con `At: stringa UTF-8 non valida`
