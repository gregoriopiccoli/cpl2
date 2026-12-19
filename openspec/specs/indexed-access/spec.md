# indexed-access Specification

## Purpose

Definisce la lettura e la scrittura per indice (`a[i]`, `a[i] := x`) di array e tuple: indici
interi da 0 e controllo dei limiti.

## Requirements

### Requirement: L'indice di un array o di una tupla va da 0 al numero di elementi meno uno

La lettura `c[i]` e la scrittura `c[i] := x` su un array o una tupla `c` SHALL usare l'elemento
in posizione `i`, contando da 0, quando `0 <= i < ` numero di elementi. Un indice fuori da
questo intervallo, negativo compreso, SHALL far fallire l'esecuzione con
`array: index <i> out of range` (o `tuple: ...`), senza leggere né modificare il contenitore.

#### Scenario: lettura valida
- **WHEN** il programma esegue `var array[int] a := [1,2]` e `? a[1]`
- **THEN** stampa `2`

#### Scenario: lettura oltre la fine
- **WHEN** il programma esegue `var array[int] a := [1,2]` e `? a[5]`
- **THEN** l'esecuzione fallisce con `array: index 5 out of range` e il codice di uscita è 1

#### Scenario: lettura con indice negativo
- **WHEN** il programma esegue `var array[int] a := [1,2]` e `? a[-1]`
- **THEN** l'esecuzione fallisce con `array: index -1 out of range`

#### Scenario: array vuoto
- **WHEN** il programma esegue `var array[int] a := []` e `? a[0]`
- **THEN** l'esecuzione fallisce con `array: index 0 out of range`

#### Scenario: scrittura con indice negativo
- **WHEN** il programma esegue `var array[int] a := [1,2]` e `a[-1] := 3`
- **THEN** l'esecuzione fallisce con `array: index -1 out of range` e l'interprete non termina in modo anomalo

#### Scenario: la scrittura oltre la fine non allunga
- **WHEN** il programma esegue `var array[int] a := [1,2]` e `a[2] := 3`
- **THEN** l'esecuzione fallisce con `array: index 2 out of range`

#### Scenario: tupla
- **WHEN** il programma esegue `var tuple[int,int] t := |1,2|` e `? t[5]`
- **THEN** l'esecuzione fallisce con `tuple: index 5 out of range`

#### Scenario: scrittura in una tupla
- **WHEN** il programma esegue `var tuple[int,int] t := |1,2|` e `t[2] := 3`
- **THEN** l'esecuzione fallisce con `tuple: index 2 out of range`

#### Scenario: riga dell'errore
- **WHEN** alla riga 4 il programma esegue `? a[9]` su un array di due elementi
- **THEN** su stderr compare `<modulo>:4: array: index 9 out of range`

### Requirement: Piu' indici su array, dict e tuple sono una catena
In un'espressione `r[e1, e2, ..., en]` con n >= 2 e `r` un array, un dict o una tupla SHALL valere
`r[e1][e2]...[en]`, con gli stessi errori di ogni passo. Gli indici sono espressioni qualunque,
valutate una volta, da sinistra a destra.

#### Scenario: lettura con tre indici
- **WHEN** il programma esegue `var array[any] b := [[[1, 2], [3, 4]], [[5, 6], [7, 8]]]` e `? b[1, 1, 0], " ", b[0, 1, 1 - 1]`
- **THEN** stampa `7 3`

#### Scenario: un indice fuori dai limiti
- **WHEN** il programma esegue `var array[any] b := [[1, 2]]` e `? b[0, 5]`
- **THEN** l'esecuzione si ferma con `array: index 5 out of range`

### Requirement: Piu' indici in un'assegnazione
`r[e1, ..., en] := v` SHALL valere `r[e1]...[e(n-1)][en] := v`: promozione, controllo di tipo e
`const` sono quelli dell'ultimo contenitore; il valore dell'espressione e' `v`.

#### Scenario: assegnazione fra matrici
- **WHEN** il programma esegue `var array[any] a := [[0, 0], [0, 0]]`, `var array[any] b := [[1, 2], [3, 4]]`, `a[1, 0] := b[0, 1]` e `? a`
- **THEN** stampa `[[0,0],[2,0]]`

#### Scenario: array e dict misti
- **WHEN** il programma esegue `var dict[any] d := {"r": [1, 2]}`, `d["r", 1] := 9` e `? d["r"]`
- **THEN** stampa `[1,9]`
