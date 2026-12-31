## RENAMED Requirements
- FROM: `### Requirement: Versione 6 dell'interfaccia`
- TO: `### Requirement: Versione 7 dell'interfaccia`

## MODIFIED Requirements

### Requirement: Versione 7 dell'interfaccia
Una libreria con almeno una func o proc `native auto` SHALL dichiarare la versione 7 dell'interfaccia, che permette al codice C++ di fermarsi quando un altro thread lo chiede e di lanciare thread. Una senza SHALL dichiarare la versione 1. La libreria SHALL NOT dipendere dalle classi C++ interne dell'interprete.

#### Scenario: con e senza native auto
- **WHEN** si esegue `cpl2-comp --native` su `numeri.cpl`, che ha func `native auto`, e su `testo.cpl`, che non ne ha
- **THEN** la prima libreria dichiara la versione 7, la seconda la 1

### Requirement: Librerie di versioni precedenti
Una libreria di soli corpi scritti a mano, che dichiara la versione 1, SHALL continuare a funzionare senza essere ricompilata. Una libreria delle versioni da 2 a 6, cioè con corpi tradotti da un compilatore di prima, e una di versione più nuova di quella conosciuta SHALL essere trattate come una libreria che non corrisponde.

#### Scenario: versione sconosciuta
- **WHEN** una libreria dichiara la versione 99 e il modulo ha una func senza corpo di riserva
- **THEN** l'`import` fallisce con un messaggio che contiene `library version 99`

#### Scenario: una libreria della versione 1
- **WHEN** si usa la libreria di `test/native_v1`, compilata con la versione 1 dell'interfaccia
- **THEN** le sue funzioni danno gli stessi risultati e gli stessi errori di prima

#### Scenario: una libreria tradotta prima
- **WHEN** si esegue un programma con la libreria di `test/native_v4`
- **THEN** girano i corpi cpl2, con la stessa uscita, e un avviso su stderr dice `it was compiled by an earlier version of cpl2: compile it again with cpl2-comp --build`
