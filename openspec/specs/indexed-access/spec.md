# indexed-access Specification

## Purpose

Definisce la lettura e la scrittura per indice (`a[i]`, `a[i] := x`) di array e tuple: indici
interi da 0 e controllo dei limiti.

## Requirements

### Requirement: L'indice di un array o di una tupla va da 0 al numero di elementi meno uno

La lettura `c[i]` e la scrittura `c[i] := x` su un array o una tupla `c` SHALL usare l'elemento
in posizione `i`, contando da 0, quando `0 <= i < ` numero di elementi. Un indice fuori da
questo intervallo, negativo compreso, SHALL far fallire l'esecuzione con
`array: index <i> fuori dai limiti` (o `tuple: ...`), senza leggere né modificare il contenitore.

#### Scenario: lettura valida
- **WHEN** il programma esegue `var array[int] a := [1,2]` e `? a[1]`
- **THEN** stampa `2`

#### Scenario: lettura oltre la fine
- **WHEN** il programma esegue `var array[int] a := [1,2]` e `? a[5]`
- **THEN** l'esecuzione fallisce con `array: index 5 fuori dai limiti` e il codice di uscita è 1

#### Scenario: lettura con indice negativo
- **WHEN** il programma esegue `var array[int] a := [1,2]` e `? a[-1]`
- **THEN** l'esecuzione fallisce con `array: index -1 fuori dai limiti`

#### Scenario: array vuoto
- **WHEN** il programma esegue `var array[int] a := []` e `? a[0]`
- **THEN** l'esecuzione fallisce con `array: index 0 fuori dai limiti`

#### Scenario: scrittura con indice negativo
- **WHEN** il programma esegue `var array[int] a := [1,2]` e `a[-1] := 3`
- **THEN** l'esecuzione fallisce con `array: index -1 fuori dai limiti` e l'interprete non termina in modo anomalo

#### Scenario: la scrittura oltre la fine non allunga
- **WHEN** il programma esegue `var array[int] a := [1,2]` e `a[2] := 3`
- **THEN** l'esecuzione fallisce con `array: index 2 fuori dai limiti`

#### Scenario: tupla
- **WHEN** il programma esegue `var tuple[int,int] t := |1,2|` e `? t[5]`
- **THEN** l'esecuzione fallisce con `tuple: index 5 fuori dai limiti`

#### Scenario: scrittura in una tupla
- **WHEN** il programma esegue `var tuple[int,int] t := |1,2|` e `t[2] := 3`
- **THEN** l'esecuzione fallisce con `tuple: index 2 fuori dai limiti`

#### Scenario: riga dell'errore
- **WHEN** alla riga 4 il programma esegue `? a[9]` su un array di due elementi
- **THEN** su stderr compare `<modulo>:4: array: index 9 fuori dai limiti`
