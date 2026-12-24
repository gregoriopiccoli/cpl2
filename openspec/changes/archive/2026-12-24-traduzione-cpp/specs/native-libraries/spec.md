## MODIFIED Requirements

### Requirement: Errori dal C++
Un'eccezione di un corpo C++ scritto a mano SHALL diventare un errore cpl2 con il testo di `what()`, il modulo e la riga della
dichiarazione, da prendere con `catch`. Un'eccezione che non deriva da `std::exception` SHALL avere il testo
`unknown C++ exception`.

#### Scenario: cpl2::error
- **WHEN** il corpo di `aggiungi` in `contatore.cpp` esegue `throw cpl2::error("the counter is closed")` e il programma stampa `e.Module(), ": ", e.Message()` nel `catch`
- **THEN** stampa `contatore: the counter is closed`

### Requirement: Librerie di versioni precedenti
Una libreria compilata con una versione precedente dell'interfaccia SHALL continuare a funzionare con un
interprete più nuovo, senza essere ricompilata. Una versione più nuova di quella conosciuta SHALL essere
trattata come una libreria che non corrisponde.

#### Scenario: versione sconosciuta
- **WHEN** una libreria dichiara la versione 99 e il modulo ha una func senza corpo di riserva
- **THEN** l'`import` fallisce con un messaggio che contiene `library version 99`

#### Scenario: una libreria della versione 1
- **WHEN** una libreria compilata con la versione 1 dell'interfaccia si usa con un interprete che conosce la 2
- **THEN** le sue funzioni danno gli stessi risultati e gli stessi errori di prima

## ADDED Requirements

### Requirement: Versione 2 dell'interfaccia
Una libreria generata da un modulo con almeno una func o proc `native auto` SHALL dichiarare la versione 2
dell'interfaccia, che porta anche riga e valore di un errore; le altre SHALL dichiarare la versione 1.

#### Scenario: un modulo senza native auto
- **WHEN** si esegue `compiler --native testo.cpl` e nessuna func di `testo` è `native auto`
- **THEN** la libreria dichiara la versione 1 e funziona anche con un interprete che conosce solo quella
