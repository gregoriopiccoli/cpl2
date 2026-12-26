# array-methods Specification

## Purpose

Definisce i metodi del tipo `array` (`Append`, `Insert`, `Remove`), chiamati con la notazione
dei metodi built-in, l'accessore `Len` (`a.Len`, metodo `get_Len`), e il letterale array come ricevente.

## Requirements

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

### Requirement: Un letterale array come ricevente

Il compilatore SHALL accettare un letterale array come ricevente di `.Nome`, seguito come ogni
riferimento da altre chiamate o `.Nome`.

#### Scenario: Len di un letterale
- **WHEN** il programma esegue `? [1,2,3].Len`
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

### Requirement: Clone copia un array in profondita'
`a.Clone()` SHALL restituire un nuovo array con lo stesso marchio di `a` (marcato con lo stesso tipo,
o aperto), i cui elementi sono copiati in profondita': array, dict e tuple contenuti si copiano a loro
volta, le istanze contenute si clonano (`class-special-methods`); numeri, stringhe, bool, date, enum,
`nil`, funzioni, classi, tipi, moduli e `File` restano gli stessi valori.

#### Scenario: copia annidata
- **WHEN** il programma esegue `var array[any] a := [1, [2, 3]]`, `var array[any] b := a.Clone()`, `b[1].Append(4)`, `? a, " ", b`
- **THEN** stampa `[1,[2,3]] [1,[2,3,4]]`

#### Scenario: il marchio resta
- **WHEN** il programma esegue `var array[float] a := [1.5]`, `var any b := a.Clone()`, `? (b is array[float])`
- **THEN** stampa `true`

### Requirement: Condivisioni e cicli si conservano
Dentro una stessa clonazione un valore raggiunto piu' volte nell'originale SHALL essere copiato una
volta sola, e la copia SHALL comparire in tutti i posti corrispondenti; un contenitore che contiene se
stesso SHALL dare una copia che contiene se stessa.

#### Scenario: un elemento condiviso
- **WHEN** il programma esegue `var array[int] x := [1]`, `var array[any] a := [x, x]`, `var array[any] b := a.Clone()`, `b[0].Append(2)`, `? b[1]`
- **THEN** stampa `[1,2]`

#### Scenario: un ciclo
- **WHEN** il programma esegue `var array[any] a := [1]`, `a.Append(a)`, `var array[any] b := a.Clone()`, `b[0] := 9`, `? b[1][0], " ", a[0]`
- **THEN** stampa `9 1`

### Requirement: Sort ordina l'array
`a.Sort()` SHALL ordinare gli elementi di `a` sul posto, in modo crescente secondo `<`, e SHALL restituire `a` stesso. I `nil` SHALL stare all'inizio e i `nan` alla fine. Elementi uguali SHALL restare nell'ordine di partenza.

#### Scenario: numeri e nil
- **WHEN** si esegue `var array[int] a := [3, nil, 1, 2]`, `a.Sort()`, `? a`
- **THEN** stampa `[nil,1,2,3]`

#### Scenario: il risultato e' l'array
- **WHEN** si esegue `? {"b": 1, "a": 2}.Keys().Sort().Len`
- **THEN** stampa `2`

#### Scenario: valori che non si confrontano
- **WHEN** si esegue `var any a := [2, 1, "a"]` e `a.Sort()` in un `try`
- **THEN** l'errore e' quello di `<` fra un `int` e una `str`, e `a` e' ancora `[2,1,a]`

### Requirement: Sort con una funzione di confronto
`a.Sort(f)` SHALL usare `f(x, y)`, che torna -1, 0 o 1 quando `x` viene prima, e' uguale o viene dopo `y`, anche per i `nil`. Un altro valore SHALL essere l'errore `Sort: the comparison gave <v>, expected -1, 0 or 1`. Dopo un errore l'array SHALL essere quello di prima.

#### Scenario: ordine inverso
- **WHEN** `rev` dichiara `<Compare[int]>` e torna -1 per `a > b`, e si esegue `[1, 3, 2].Sort(rev)`
- **THEN** il risultato e' `[3,2,1]`

#### Scenario: una differenza
- **WHEN** il confronto torna `a - b` e l'array e' `[1, 9]`
- **THEN** l'esecuzione fallisce con un errore che comincia con `Sort: the comparison gave`

### Requirement: Sort accetta solo confronti dichiarati
L'argomento di `Sort` SHALL essere `nil` o una func che dichiara `<Compare[X]>`, con qualunque opzione dell'interprete. Se l'array e' marcato con elementi di tipo `S`, `S` SHALL essere un sottotipo di `X`.

#### Scenario: firma giusta senza dichiarazione
- **WHEN** `altra(int a, int b)` torna un `int` ma non dichiara `<Compare[int]>`, e si esegue `[1, 2].Sort(altra)`
- **THEN** e' un errore a runtime che nomina `Sort` e `altra`

#### Scenario: una classe base
- **WHEN** `perNome` dichiara `<Compare[Persona]>` e `a` e' un `array[Studente]`, con `Studente` derivata da `Persona`
- **THEN** `a.Sort(perNome)` ordina l'array

### Requirement: Sort su un array costante
`Sort` su un array congelato SHALL essere l'errore `Sort: the value is constant and cannot be modified`.

#### Scenario: const
- **WHEN** si esegue `const array[int] a := [2, 1]` e `a.Sort()`
- **THEN** l'esecuzione fallisce con quell'errore
