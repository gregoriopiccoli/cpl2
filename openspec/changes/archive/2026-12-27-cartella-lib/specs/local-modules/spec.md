## ADDED Requirements

### Requirement: Moduli interni di una libreria

Un modulo interno trovato in una cartella di `--path` o in `lib` SHALL essere importabile solo dai moduli della sua stessa cartella su disco e dalla sua facciata. Se sta direttamente nella cartella di ricerca il messaggio SHALL nominare quella cartella.

#### Scenario: dal programma
- **WHEN** `/opt/cpl2/lib/base` e' interno e il programma `main`, in un'altra cartella, contiene alla riga 1 `import base`
- **THEN** su stderr compare `main:1: module base is local to /opt/cpl2/lib`

#### Scenario: dalla libreria
- **WHEN** `lib/base` e' interno, `lib/tui` contiene `import base` e il programma importa `tui`
- **THEN** l'import riesce
