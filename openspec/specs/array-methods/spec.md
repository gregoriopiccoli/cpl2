# array-methods Specification

## Purpose

Definisce i metodi del tipo `array` (`Len`, `Append`, `Insert`, `Remove`), chiamati con la
notazione dei metodi built-in, e il letterale array come ricevente.

## Requirements

### Requirement: Len restituisce il numero di elementi

`a.Len()` SHALL restituire il numero di elementi dell'array come `int`.

#### Scenario: array con elementi
- **WHEN** il programma esegue `var array[int] a := [1,2,3]` e `? a.Len()`
- **THEN** stampa `3`

#### Scenario: array vuoto
- **WHEN** il programma esegue `var array[int] a := []` e `? a.Len()`
- **THEN** stampa `0`

### Requirement: Append aggiunge in fondo

`a.Append(any value)` SHALL aggiungere `value` (anche `nil`) come ultimo elemento dell'array,
modificando l'array stesso, e SHALL restituire `nil`.

#### Scenario: aggiunta
- **WHEN** il programma esegue `var array[int] a := [1,2]`, `a.Append(3)` e `? a`
- **THEN** stampa `[1,2,3]`

#### Scenario: l'array è condiviso
- **WHEN** il programma esegue `var array[int] a := [1]`, `var array[int] b := a`, `b.Append(2)` e `? a`
- **THEN** stampa `[1,2]`

### Requirement: Insert inserisce prima di una posizione

`a.Insert(int! index, any value)` SHALL inserire `value` prima dell'elemento di indice
`index` (0-based); `index` uguale a `a.Len()` SHALL aggiungere in fondo. Un `index` negativo o
maggiore di `a.Len()` SHALL fallire con `Insert: index fuori dai limiti`. Restituisce `nil`.

#### Scenario: inserimento in testa
- **WHEN** il programma esegue `var array[int] a := [2,3]`, `a.Insert(0,1)` e `? a`
- **THEN** stampa `[1,2,3]`

#### Scenario: inserimento in fondo
- **WHEN** il programma esegue `var array[int] a := [1,2]`, `a.Insert(2,3)` e `? a`
- **THEN** stampa `[1,2,3]`

#### Scenario: indice oltre la fine
- **WHEN** il programma esegue `var array[int] a := [1,2]` e `a.Insert(3,0)`
- **THEN** l'esecuzione fallisce con `Insert: index fuori dai limiti`

### Requirement: Remove toglie e restituisce un elemento

`a.Remove(int! index)` SHALL togliere l'elemento di indice `index` (0-based), spostando di
una posizione quelli successivi, e SHALL restituirlo. Un `index` negativo o non minore di
`a.Len()` (anche su un array vuoto) SHALL fallire con `Remove: index fuori dai limiti`.

#### Scenario: rimozione
- **WHEN** il programma esegue `var array[int] a := [1,2,3]`, `? a.Remove(1)` e `? a`
- **THEN** stampa `2` e poi `[1,3]`

#### Scenario: array vuoto
- **WHEN** il programma esegue `var array[int] a := []` e `? a.Remove(0)`
- **THEN** l'esecuzione fallisce con `Remove: index fuori dai limiti`

#### Scenario: indice negativo
- **WHEN** il programma esegue `var array[int] a := [1]` e `? a.Remove(-1)`
- **THEN** l'esecuzione fallisce con `Remove: index fuori dai limiti`

### Requirement: Firme ed errori dei metodi di array

I metodi di `array` SHALL seguire il protocollo dei metodi built-in e stamparsi con la loro firma:
`<func int array.Len() -- built-in>`, `<proc array.Append(any value) -- built-in>`,
`<proc array.Insert(int! index, any value) -- built-in>`,
`<func any array.Remove(int! index) -- built-in>`. Un nome che non è un metodo SHALL fallire
con `array: method '<nome>' not found`.

#### Scenario: stampa
- **WHEN** il programma esegue `var array[int] a := []` e `? a.Remove`
- **THEN** stampa `<func any array.Remove(int! index) -- built-in>`

#### Scenario: metodo inesistente
- **WHEN** il programma esegue `var array[int] a := []` e `? a.Pippo()`
- **THEN** l'esecuzione fallisce con `array: method 'Pippo' not found`

#### Scenario: parametro per nome
- **WHEN** il programma esegue `var array[int] a := [1]`, `a.Insert(value:=0, index:=0)` e `? a`
- **THEN** stampa `[0,1]`

### Requirement: Un letterale array come ricevente

Il compilatore SHALL accettare un letterale array come ricevente di `.Nome`, seguito come ogni
riferimento da altre chiamate o `.Nome`.

#### Scenario: Len di un letterale
- **WHEN** il programma esegue `? [1,2,3].Len()`
- **THEN** il sorgente compila senza errori e stampa `3`

### Requirement: Gli elementi aggiunti seguono il tipo dell'array

`Append` e `Insert` su un array marcato `E` (vedi `typed-containers`) SHALL promuovere a float un
int quando `E` richiede un float e, con `--typecheck`, SHALL fallire con un errore di tipo se il
valore non sta in `E`, senza modificare l'array. Su un array aperto SHALL aggiungere qualunque
valore.

#### Scenario: elemento di altro tipo con typecheck
- **WHEN** il programma, eseguito con `--typecheck`, esegue `var array[int] a := [1]` e `a.Append("x")`
- **THEN** l'esecuzione si ferma con un errore di tipo e l'array resta `[1]`

#### Scenario: elemento di altro tipo senza typecheck
- **WHEN** il programma, eseguito senza `--typecheck`, esegue `var array[int] a := [1]`, `a.Append("x")` e `? a`
- **THEN** stampa `[1,x]`

#### Scenario: Insert in un array di float
- **WHEN** il programma esegue `var array[float] a := [2.5]`, `a.Insert(0, 1)` e `? a`
- **THEN** stampa `[1.0,2.5]`

#### Scenario: array aperto
- **WHEN** il programma, eseguito con `--typecheck`, esegue `var any a := [1]`, `a.Append("x")` e `? a`
- **THEN** stampa `[1,x]`
