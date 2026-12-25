## ADDED Requirements

### Requirement: SaveHeader

`f.SaveHeader(header := "Header", major := 1, minor := 0)` SHALL scrivere la riga `* --- <header> Vers. <major>.<minor>`. Un `header` con un a capo o un ritorno carrello,
o un numero negativo, SHALL essere un errore a runtime.

#### Scenario: la riga
- **WHEN** il programma esegue `m.SaveHeader("Magazzino", 2, 1)` su un `MemFile` vuoto
- **THEN** `m.Text()` e' `* --- Magazzino Vers. 2.1\n`

### Requirement: RetrieveHeader

`f.RetrieveHeader(header := "Header", major := 1, minor := 0, raiseerror := true)` SHALL leggere la riga corrente e restituire `true` quando e' un'intestazione con quel
nome e una versione non piu' nuova: `major` del file minore, oppure uguale con `minor` del file non maggiore. Altrimenti SHALL essere un errore, o `false` con `raiseerror`
uguale a `false`; la riga SHALL essere comunque letta.

#### Scenario: file di una versione precedente
- **WHEN** il file comincia con `* --- Magazzino Vers. 1.9` e il programma esegue `f.RetrieveHeader("Magazzino", 2, 1)`
- **THEN** ottiene `true` e la lettura e' alla riga seguente

#### Scenario: file piu' nuovo
- **WHEN** il file `d.txt` comincia con `* --- Magazzino Vers. 3.0` e il programma esegue `f.RetrieveHeader("Magazzino", 2, 1)`
- **THEN** l'esecuzione fallisce con `RetrieveHeader: d.txt:1: wrong major version: 3, expected at most 2`

#### Scenario: senza errore
- **WHEN** nello stesso caso il programma passa `raiseerror := false`
- **THEN** ottiene `false`

### Requirement: QueryHeader

`f.QueryHeader(@header, @major, @minor)` SHALL guardare la prima riga del file senza spostare la lettura; se e' un'intestazione SHALL mettere nome e numeri nelle variabili
passate, tutte facoltative, e restituire `true`, altrimenti SHALL restituire `false` senza modificarle.

#### Scenario: dopo qualche lettura
- **WHEN** il file ha l'intestazione `Magazzino` 2.1 e due valori, il programma legge intestazione e primo valore ed esegue `f.QueryHeader(@h, @ma, @mi)`
- **THEN** ottiene `true`, `h` e' `"Magazzino"`, `ma` e' `2`, `mi` e' `1`, e `Retrieve()` legge il secondo valore

#### Scenario: nessuna intestazione
- **WHEN** la prima riga del file e' `12`
- **THEN** `QueryHeader(@h)` da' `false` e `h` non cambia

### Requirement: Intestazioni con il BOM

`RetrieveHeader` e `QueryHeader` SHALL saltare un BOM UTF-8 all'inizio della riga, scritto dal vecchio cpl; `SaveHeader` SHALL non scriverlo.

#### Scenario: file del vecchio cpl
- **WHEN** il file comincia con il BOM seguito da `* --- Header Vers. 1.0`
- **THEN** `f.RetrieveHeader()` da' `true`
