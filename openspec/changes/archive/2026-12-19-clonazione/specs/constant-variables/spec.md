## ADDED Requirements

### Requirement: La copia di una costante e' modificabile
La copia fatta da `Clone()` di un valore congelato (un array, un dict, una tupla o un'istanza
raggiunti da una costante) SHALL NOT essere congelata, in nessuna sua parte; l'originale resta
congelato.

#### Scenario: modificare la copia di una costante
- **WHEN** il programma esegue `const array[any] K := [1, [2]]`, `var array[any] c := K.Clone()`, `c[1].Append(3)`, `c[0] := 9`, `? c, " ", K`
- **THEN** stampa `[9,[2,3]] [1,[2]]`

#### Scenario: l'originale resta congelato
- **WHEN** dopo lo scenario precedente il programma esegue `K[1].Append(3)`
- **THEN** l'esecuzione si ferma con `Append: the value is constant and cannot be modified`
