# Spec Delta

## ADDED Requirements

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

## MODIFIED Requirements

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
