## MODIFIED Requirements

### Requirement: I metodi seguono il protocollo di chiamata dei built-in

Un metodo built-in SHALL accettare argomenti posizionali e per nome, dare il default o `nil` ai
parametri non passati e controllare sempre il tipo degli argomenti, anche senza `--typecheck`,
con le stesse regole e gli stessi messaggi delle funzioni built-in; il ricevente non è un
parametro e non si passa.

#### Scenario: parametro per nome
- **WHEN** il programma esegue `? "pippo".Left(count:=2)`
- **THEN** stampa `pi`

#### Scenario: tipo sbagliato
- **WHEN** il programma esegue `? "pippo".Left("a")`
- **THEN** l'esecuzione fallisce con `Left: count: il valore a non e' compatibile con il tipo int!`

#### Scenario: troppi argomenti
- **WHEN** il programma esegue `? "pippo".Left(1,2)`
- **THEN** l'esecuzione fallisce con `too many parameters calling Left`

### Requirement: La stampa di un metodo mostra tipo e firma

Stampare un metodo built-in SHALL mostrare la firma come per le funzioni built-in, qualificata
con il nome del tipo che lo espone al posto del modulo:
`<func <ritorno> <tipo>.<nome>(<parametri>) -- built-in>`.

#### Scenario: stampa di Left
- **WHEN** il programma esegue `? "pippo".Left`
- **THEN** stampa `<func str str.Left(int! count) -- built-in>`
