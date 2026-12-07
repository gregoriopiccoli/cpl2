# Spec Delta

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
- **THEN** l'esecuzione fallisce con `Left: count: value a is not compatible with type int!`

#### Scenario: troppi argomenti
- **WHEN** il programma esegue `? "pippo".Left(1,2)`
- **THEN** l'esecuzione fallisce con `too many parameters calling Left`

### Requirement: Un metodo inesistente o un'assegnazione sono errori

Leggere da un valore con metodi un nome che non è un suo metodo né un suo accessore SHALL fallire
con `<tipo>: method '<nome>' not found`. Assegnare un nome su un tale valore (`v.Nome := x`) SHALL
fallire con `<tipo>: methods cannot be assigned`, oppure con `<tipo>: <nome> is read-only`
quando `<nome>` è un accessore. I valori di un tipo senza metodi registrati SHALL comportarsi
come prima di questa capability.

#### Scenario: metodo inesistente
- **WHEN** il programma esegue `? "pippo".Pippo()`
- **THEN** l'esecuzione fallisce con `str: method 'Pippo' not found`

#### Scenario: assegnazione
- **WHEN** il programma esegue `var str s := "pippo"` e `s.Left := 1`
- **THEN** l'esecuzione fallisce con `str: methods cannot be assigned`

#### Scenario: assegnazione a un accessore
- **WHEN** il programma esegue `var str s := "pippo"` e `s.Len := 1`
- **THEN** l'esecuzione fallisce con `str: Len is read-only`

#### Scenario: tipo senza metodi
- **WHEN** il programma esegue `var int i := 1` e `? i.Left(1)`
- **THEN** l'esecuzione fallisce con lo stesso errore di prima di questa capability
