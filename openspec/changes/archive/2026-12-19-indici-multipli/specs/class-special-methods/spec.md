## ADDED Requirements

### Requirement: Multislice legge un'istanza con piu' indici
`c[e1, ..., en]` (n >= 2) con `c` istanza SHALL chiamare `c.Multislice(e1, ..., en)` e valere il suo
risultato; senza il metodo l'errore e' `class <m>.<C>: Multislice not defined`. Gli indici sono
argomenti posizionali: numero, default, variadici e tipi seguono le regole delle chiamate.

#### Scenario: una matrice
- **WHEN** la classe `M` ha `var array[int] v := [1, 2, 3, 4]` e `func int Multislice(int i, int j)` con `result := v[i * 2 + j]`, e il programma esegue `? M()[1, 0]`
- **THEN** stampa `3`

#### Scenario: senza Multislice
- **WHEN** la classe `C` di `m` non ha `Multislice` e il programma esegue `? C()[1, 2]`
- **THEN** l'esecuzione si ferma con `class m.C: Multislice not defined`

### Requirement: Multistoreslice scrive un'istanza con piu' indici
`c[e1, ..., en] := v` con `c` istanza SHALL chiamare `c.Multistoreslice(v, e1, ..., en)` (il valore per
primo); senza il metodo l'errore e' `class <m>.<C>: Multistoreslice not defined`.

#### Scenario: indici variadici
- **WHEN** la classe `T` ha `var array[int] ultimo := []` e `proc Multistoreslice(int v, int idx ...)` con `ultimo := idx`, `ultimo.Append(v)`, e il programma esegue `var T t := T()`, `t[1, 2, 3] := 9`, `? t.ultimo`
- **THEN** stampa `[1,2,3,9]`

### Requirement: La forma di Multislice e Multistoreslice si controlla alla chiusura della classe
`Multislice` SHALL essere una `func` e `Multistoreslice` una `proc` con almeno due parametri, entrambi
non generici, altrimenti la definizione della classe SHALL fallire con `class <m>.<C>: Multislice
must be a func`, `class <m>.<C>: Multistoreslice must be a proc with at least two parameters` o
`... cannot be generic`.

#### Scenario: Multistoreslice con un solo parametro
- **WHEN** la classe `C` di `m` dichiara `proc Multistoreslice(any v)`
- **THEN** la definizione fallisce con `class m.C: Multistoreslice must be a proc with at least two parameters`
