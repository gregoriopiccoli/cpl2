# Spec Delta

## MODIFIED Requirements

### Requirement: Insert inserisce prima di una posizione

`a.Insert(int! index, any value)` SHALL inserire `value` prima dell'elemento di indice
`index` (0-based); `index` uguale a `a.Len` SHALL aggiungere in fondo. Un `index` negativo o
maggiore di `a.Len` SHALL fallire con `Insert: index out of range`. Restituisce `nil`.

#### Scenario: inserimento in testa
- **WHEN** il programma esegue `var array[int] a := [2,3]`, `a.Insert(0,1)` e `? a`
- **THEN** stampa `[1,2,3]`

#### Scenario: inserimento in fondo
- **WHEN** il programma esegue `var array[int] a := [1,2]`, `a.Insert(2,3)` e `? a`
- **THEN** stampa `[1,2,3]`

#### Scenario: indice oltre la fine
- **WHEN** il programma esegue `var array[int] a := [1,2]` e `a.Insert(3,0)`
- **THEN** l'esecuzione fallisce con `Insert: index out of range`

### Requirement: Remove toglie e restituisce un elemento

`a.Remove(int! index)` SHALL togliere l'elemento di indice `index` (0-based), spostando di
una posizione quelli successivi, e SHALL restituirlo. Un `index` negativo o non minore di
`a.Len` (anche su un array vuoto) SHALL fallire con `Remove: index out of range`.

#### Scenario: rimozione
- **WHEN** il programma esegue `var array[int] a := [1,2,3]`, `? a.Remove(1)` e `? a`
- **THEN** stampa `2` e poi `[1,3]`

#### Scenario: array vuoto
- **WHEN** il programma esegue `var array[int] a := []` e `? a.Remove(0)`
- **THEN** l'esecuzione fallisce con `Remove: index out of range`

#### Scenario: indice negativo
- **WHEN** il programma esegue `var array[int] a := [1]` e `? a.Remove(-1)`
- **THEN** l'esecuzione fallisce con `Remove: index out of range`

### Requirement: Firme ed errori dei metodi di array

I metodi di `array` SHALL seguire il protocollo dei metodi built-in e stamparsi con la loro firma:
`<func int array.get_Len() -- built-in>`, `<proc array.Append(any value) -- built-in>`,
`<proc array.Insert(int! index, any value) -- built-in>`,
`<func any array.Remove(int! index) -- built-in>`. Un nome che non è un metodo SHALL fallire
con `array: method '<nome>' not found`; `a.Len := x` SHALL fallire con `array: Len is read-only`.

#### Scenario: stampa
- **WHEN** il programma esegue `var array[int] a := []` e `? a.Remove`
- **THEN** stampa `<func any array.Remove(int! index) -- built-in>`

#### Scenario: metodo inesistente
- **WHEN** il programma esegue `var array[int] a := []` e `? a.Pippo()`
- **THEN** l'esecuzione fallisce con `array: method 'Pippo' not found`

#### Scenario: assegnazione a Len
- **WHEN** il programma esegue `var array[int] a := []` e `a.Len := 1`
- **THEN** l'esecuzione fallisce con `array: Len is read-only`

#### Scenario: parametro per nome
- **WHEN** il programma esegue `var array[int] a := [1]`, `a.Insert(value:=0, index:=0)` e `? a`
- **THEN** stampa `[0,1]`
