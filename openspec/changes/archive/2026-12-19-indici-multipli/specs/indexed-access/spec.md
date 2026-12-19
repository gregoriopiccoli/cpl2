## ADDED Requirements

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
