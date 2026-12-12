# Spec Delta

## MODIFIED Requirements

### Requirement: Len restituisce il numero di elementi

`a.Len` SHALL valere il numero di elementi dell'array come `int`: e' l'accessore del metodo
`get_Len()` (vedi builtin-methods), non un metodo. `a.Len()` SHALL fallire, perche' chiama un `int`.

#### Scenario: array con elementi
- **WHEN** il programma esegue `var array[int] a := [1,2,3]` e `? a.Len`
- **THEN** stampa `3`

#### Scenario: array vuoto
- **WHEN** il programma esegue `var array[int] a := []` e `? a.Len`
- **THEN** stampa `0`

#### Scenario: get_Len
- **WHEN** il programma esegue `var array[int] a := [1,2]` e `? a.get_Len()`
- **THEN** stampa `2`

#### Scenario: con le parentesi
- **WHEN** il programma esegue `var array[int] a := [1,2]` e `? a.Len()`
- **THEN** l'esecuzione fallisce con `call (with interpreter) not implemented`

### Requirement: Insert inserisce prima di una posizione

`a.Insert(int! index, any value)` SHALL inserire `value` prima dell'elemento di indice
`index` (0-based); `index` uguale a `a.Len` SHALL aggiungere in fondo. Un `index` negativo o
maggiore di `a.Len` SHALL fallire con `Insert: index fuori dai limiti`. Restituisce `nil`.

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
`a.Len` (anche su un array vuoto) SHALL fallire con `Remove: index fuori dai limiti`.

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
`<func int array.get_Len() -- built-in>`, `<proc array.Append(any value) -- built-in>`,
`<proc array.Insert(int! index, any value) -- built-in>`,
`<func any array.Remove(int! index) -- built-in>`. Un nome che non è un metodo SHALL fallire
con `array: method '<nome>' not found`; `a.Len := x` SHALL fallire con `array: Len e' in sola lettura`.

#### Scenario: stampa
- **WHEN** il programma esegue `var array[int] a := []` e `? a.Remove`
- **THEN** stampa `<func any array.Remove(int! index) -- built-in>`

#### Scenario: metodo inesistente
- **WHEN** il programma esegue `var array[int] a := []` e `? a.Pippo()`
- **THEN** l'esecuzione fallisce con `array: method 'Pippo' not found`

#### Scenario: assegnazione a Len
- **WHEN** il programma esegue `var array[int] a := []` e `a.Len := 1`
- **THEN** l'esecuzione fallisce con `array: Len e' in sola lettura`

#### Scenario: parametro per nome
- **WHEN** il programma esegue `var array[int] a := [1]`, `a.Insert(value:=0, index:=0)` e `? a`
- **THEN** stampa `[0,1]`

### Requirement: Un letterale array come ricevente

Il compilatore SHALL accettare un letterale array come ricevente di `.Nome`, seguito come ogni
riferimento da altre chiamate o `.Nome`.

#### Scenario: Len di un letterale
- **WHEN** il programma esegue `? [1,2,3].Len`
- **THEN** il sorgente compila senza errori e stampa `3`
