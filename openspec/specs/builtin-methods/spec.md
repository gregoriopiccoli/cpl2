# builtin-methods Specification

## Purpose

Definisce i metodi built-in per tipo: funzioni scritte in C++ registrate per un tipo di valore e
chiamate su un valore con la notazione `valore.Metodo(...)`.

## Requirements

### Requirement: Un nome letto da un valore con metodi dà il metodo legato

Leggendo `v.Nome` da un valore il cui tipo ha metodi built-in registrati, l'interprete SHALL
produrre il metodo `Nome` legato a `v`. Chiamarlo SHALL eseguire il metodo con `v` come
ricevente. Il metodo legato SHALL essere un valore come gli altri: si può assegnare a un nome
dichiarato `any` e chiamare in seguito, sempre sul ricevente da cui è stato letto.

#### Scenario: chiamata diretta
- **WHEN** il programma esegue `var str s := "pippo"` e `? s.Left(3)`
- **THEN** stampa `pip`

#### Scenario: metodo come valore
- **WHEN** il programma esegue `var str s := "pippo"`, `var any f := s.Left` e `? f(2)`
- **THEN** stampa `pi`

#### Scenario: chiamate concatenate
- **WHEN** il programma esegue `? "pippo".Left(3).Upper()`
- **THEN** stampa `PIP`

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

### Requirement: Un metodo inesistente o un'assegnazione sono errori

Leggere da un valore con metodi un nome che non è un suo metodo né un suo accessore SHALL fallire
con `<tipo>: method '<nome>' not found`. Assegnare un nome su un tale valore (`v.Nome := x`) SHALL
fallire con `<tipo>: i metodi non si assegnano`, oppure con `<tipo>: <nome> e' in sola lettura`
quando `<nome>` è un accessore. I valori di un tipo senza metodi registrati SHALL comportarsi
come prima di questa capability.

#### Scenario: metodo inesistente
- **WHEN** il programma esegue `? "pippo".Pippo()`
- **THEN** l'esecuzione fallisce con `str: method 'Pippo' not found`

#### Scenario: assegnazione
- **WHEN** il programma esegue `var str s := "pippo"` e `s.Left := 1`
- **THEN** l'esecuzione fallisce con `str: i metodi non si assegnano`

#### Scenario: assegnazione a un accessore
- **WHEN** il programma esegue `var str s := "pippo"` e `s.Len := 1`
- **THEN** l'esecuzione fallisce con `str: Len e' in sola lettura`

#### Scenario: tipo senza metodi
- **WHEN** il programma esegue `var int i := 1` e `? i.Left(1)`
- **THEN** l'esecuzione fallisce con lo stesso errore di prima di questa capability

### Requirement: Un metodo get_X di un tipo rende v.X un accessore

Quando il tipo di un valore non ha un metodo built-in `X` ma ha un metodo built-in `get_X` senza
parametri, la lettura `v.X` SHALL eseguire subito `get_X` sul valore e valere il suo risultato,
come `o.X` per gli accessori delle classi. `get_X` SHALL restare un metodo normale (`v.get_X()`,
`v.get_X` legato). I messaggi d'errore del corpo SHALL usare il nome `X`.

#### Scenario: lettura
- **WHEN** il programma esegue `? "pippo".Len`
- **THEN** stampa `5`

#### Scenario: chiamata diretta e stampa
- **WHEN** il programma esegue `? "pippo".get_Len()` e `? "pippo".get_Len`
- **THEN** stampa `5` e poi `<func int str.get_Len() -- built-in>`

#### Scenario: un metodo ha la precedenza
- **WHEN** un tipo ha sia `X` sia `get_X` fra i metodi built-in
- **THEN** `v.X` da' il metodo legato `X`, come prima
