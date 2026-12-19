## ADDED Requirements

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
