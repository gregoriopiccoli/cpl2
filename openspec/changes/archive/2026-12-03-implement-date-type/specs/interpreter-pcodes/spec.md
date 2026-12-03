# Spec Delta

## ADDED Requirements

### Requirement: Esecuzione del p-code DATE_TYPE

L'interprete SHALL eseguire il p-code `DATE_TYPE`, p-code senza operando, spingendo in cima allo
stack di esecuzione l'oggetto tipo che rappresenta il tipo `date`. La profondita' dello stack
SHALL aumentare di 1.

#### Scenario: Tipo date

- **WHEN** viene eseguito `DATE_TYPE`
- **THEN** lo stack di esecuzione contiene in cima l'oggetto tipo `date`

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `DATE_TYPE` su uno stack di esecuzione a una certa profondita'
- **THEN** la profondita' aumenta di 1 e in cima c'e' il tipo `date`

#### Scenario: Il tipo stampa il suo nome

- **WHEN** viene stampato l'oggetto tipo prodotto da `DATE_TYPE`
- **THEN** la rappresentazione testuale e' `date`

### Requirement: Esecuzione del p-code DATE_CONST

L'interprete SHALL eseguire il p-code `DATE_CONST`, il cui operando e' la data come otto cifre
`YYYYMMDD` cosi' come la scrive il compilatore, spingendo in cima allo stack di esecuzione un
valore data con quell'anno, mese e giorno. La profondita' dello stack SHALL aumentare di 1.

#### Scenario: Costante data

- **WHEN** viene eseguito `? #20261011`
- **THEN** l'output e' `2026-10-11`

#### Scenario: Effetto sullo stack

- **WHEN** viene eseguito `DATE_CONST 20261011` con lo stack a una certa profondita'
- **THEN** la profondita' aumenta di 1 e in cima c'e' la data `2026-10-11`

### Requirement: DATE_CONST e' condivisa e valida al caricamento

Il valore di `DATE_CONST` SHALL essere costruito una volta sola al caricamento del p-code e
condiviso a ogni esecuzione dell'istruzione; nessuna operazione SHALL modificarlo. Un operando
che non e' una data di calendario valida SHALL essere un errore a runtime riportato da `main`
come gli altri, senza eseguire il programma.

#### Scenario: La costante non viene modificata

- **WHEN** lo stesso p-code `DATE_CONST 20261011` viene eseguito piu' volte e il valore e'
  confrontato o assegnato a una variabile
- **THEN** ogni esecuzione produce lo stesso valore `2026-10-11`

#### Scenario: Operando non valido in un p-code scritto a mano

- **WHEN** un `.pcd` scritto a mano contiene `DATE_CONST 20261301`
- **THEN** l'esecuzione fallisce con un errore a runtime e il programma non parte

### Requirement: DATE_TYPE e DATE_CONST non sono piu' p-code non implementati

L'interprete SHALL riconoscere `DATE_TYPE` e `DATE_CONST` nella fabbrica dei p-code:
l'esecuzione di un `.pcd` che li contiene non SHALL terminare con l'errore
`pcode not implemented`.

#### Scenario: Programma con una costante data

- **WHEN** viene eseguito il `.pcd` compilato da `var date d := #20261011` seguito da `? d`
- **THEN** l'esecuzione termina con exit 0 e l'output e' `2026-10-11`

### Requirement: Rappresentazione leggibile dei p-code della data

`asm` SHALL rappresentare `DATE_TYPE` senza operando e `DATE_CONST` con l'operando di otto
cifre, cosi' come sono nel `.pcd`.

#### Scenario: Listing di un programma con una data

- **WHEN** si legge con `./asm` il p-code compilato da `var date d := #20261011`
- **THEN** il listing contiene `DATE_TYPE` e `DATE_CONST 20261011`
