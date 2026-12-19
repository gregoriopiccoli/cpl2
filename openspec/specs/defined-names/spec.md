# defined-names Specification

## Purpose
Definisce l'accessore `Dict`, presente su ogni valore, che restituisce i nomi definiti dal valore
(attributi e metodi, nomi di un modulo, valori di un enum, metodi di un tipo built-in), e la parola
riservata `Dict`.

## Requirements

### Requirement: Ogni valore ha l'accessore Dict

Su qualunque valore `v`, l'espressione `v.Dict` SHALL valere un nuovo array marcato `array[str]`
che contiene, una volta sola ciascuno, i nomi definiti dal valore secondo i requisiti che seguono.
L'ordine degli elementi SHALL NOT essere specificato. L'array SHALL NOT contenere `Dict` ne' alcun
nome che contiene un punto. L'array SHALL essere una copia: modificarlo non cambia il valore.

#### Scenario: tipo del risultato
- **WHEN** il programma esegue `? (thismodule.Dict is array[str])`
- **THEN** stampa `true`

#### Scenario: copia
- **WHEN** il programma esegue `var any n := "abc".Dict`, poi `n.Append("x")` e `? ("abc".Dict.Len = n.Len - 1)`
- **THEN** stampa `true`

### Requirement: Dict di un'istanza e di una classe

Su un'istanza `Dict` SHALL contenere gli attributi e i metodi della sua classe, propri ed ereditati
da ogni base, compresi gli attributi non ancora letti ne' scritti. Su una classe `C.Dict` SHALL
contenere gli stessi nomi. I metodi accessori SHALL comparire con il loro nome (`get_x`, `set_x`) e
SHALL NOT produrre il nome `x`. I metodi speciali (`Init`, `Slice`, `Storeslice`) SHALL comparire
come gli altri metodi. Gli inizializzatori nascosti degli attributi SHALL NOT comparire.

#### Scenario: istanza con base
- **WHEN** il programma dichiara `class B` con `var int b` e `func int fb()`, poi `class C(B)` con `var int a := 1`, `proc Init()` e `func int get_x()`, e esegue `var C c := C()` e stampa ogni elemento di `c.Dict` con `for each`
- **THEN** stampa, in un ordine qualsiasi, esattamente `a`, `Init`, `get_x`, `b`, `fb`

#### Scenario: classe
- **WHEN** lo stesso programma confronta `C.Dict.Len` con `c.Dict.Len`
- **THEN** i due numeri sono uguali

#### Scenario: this in un metodo
- **WHEN** lo stesso programma aggiunge a `C` il metodo `proc mostra()` che esegue `? this.Dict.Len`, e chiama `c.mostra()`
- **THEN** stampa `6`: i cinque nomi di prima piu' `mostra`

### Requirement: Dict di un modulo

Su un modulo (`q1.Dict` dopo `import q1`, `thismodule.Dict`, `this.Dict` fuori dalle classi)
`Dict` SHALL contenere i nomi che il modulo ha dichiarato fino a quel momento: variabili,
func/proc, classi, enum, type, i simboli degli `import` e i nomi presi con `from`. I built-in SHALL
NOT comparire.

#### Scenario: modulo importato
- **WHEN** il modulo `q1` dichiara `var int i`, `func int f()` e `enum colore rosso, verde`, e il programma esegue `import q1` e stampa ogni elemento di `q1.Dict`
- **THEN** stampa, in un ordine qualsiasi, esattamente `i`, `f`, `colore`

#### Scenario: modulo corrente
- **WHEN** il programma esegue `import q1` e poi `var int k` e stampa ogni elemento di `thismodule.Dict`
- **THEN** fra i nomi stampati compaiono `q1` e `k` e non compare `At`

### Requirement: Dict di un modulo nativo e dei built-in

Su un modulo nativo `Dict` SHALL contenere le sue funzioni e procedure. Su `builtin` SHALL
contenere i nomi dichiarati nel contesto dei built-in.

#### Scenario: time
- **WHEN** il programma esegue `import time` e stampa ogni elemento di `time.Dict`
- **THEN** stampa, in un ordine qualsiasi, esattamente `Date` e `Milliseconds`

#### Scenario: builtin
- **WHEN** il programma stampa ogni elemento di `builtin.Dict`
- **THEN** fra i nomi stampati compaiono `At`, `RAt`, `MakeDate` e `typecheck`

### Requirement: Dict di un enum

Su un enum `Dict` SHALL contenere i nomi dei suoi valori. Su un valore di un enum SHALL valere come
per ogni altro valore senza metodi.

#### Scenario: valori
- **WHEN** il programma dichiara `enum alfa a1, a2, a3` e stampa ogni elemento di `alfa.Dict`
- **THEN** stampa, in un ordine qualsiasi, esattamente `a1`, `a2`, `a3`

#### Scenario: valore di un enum
- **WHEN** il programma esegue `? alfa.a1.Dict`
- **THEN** stampa `[]`

### Requirement: Dict di un valore built-in

Su un valore di un tipo che ha metodi built-in (`str`, `array`, `dict`, `tuple`, `date`,
`datetime`, `clocktime`, `error`) `Dict` SHALL contenere i nomi dei metodi del tipo; un accessore
built-in SHALL comparire con il nome del suo metodo (`get_Len`) e SHALL NOT produrre il nome
dell'accessore (`Len`). Su ogni altro valore (`int`, `float`, `bool`, `nil`, proc, func, metodi,
tipi) SHALL contenere i metodi built-in del suo tipo, cioe' oggi nessuno.

#### Scenario: stringa
- **WHEN** il programma stampa ogni elemento di `"abc".Dict`
- **THEN** stampa, in un ordine qualsiasi, esattamente `Left`, `Right`, `Substr`, `get_Len`, `Upper`, `Lower`, `Trim`, `At`, `RAt`

#### Scenario: array letterale
- **WHEN** il programma stampa ogni elemento di `[1,2].Dict`
- **THEN** stampa, in un ordine qualsiasi, esattamente `get_Len`, `Append`, `Insert`, `Remove`

#### Scenario: intero e nil
- **WHEN** il programma esegue `var int n := 3`, `var any z` e `? n.Dict, " ", z.Dict`
- **THEN** stampa `[] []`

### Requirement: Dict e' una parola riservata

`Dict` SHALL essere una parola riservata: SHALL NOT poter essere il nome di una variabile, di un
parametro, di un membro di classe, di una func, di una proc, di una classe, di un enum, di un suo
valore o di un type. SHALL comparire solo dopo un punto, in lettura; `x.Dict := v` SHALL essere un
errore di sintassi. Le parole `dict` e `Dict` SHALL restare distinte.

#### Scenario: dichiarazione
- **WHEN** viene compilato un sorgente con `var int Dict`
- **THEN** il compilatore riporta un errore di sintassi con il suggerimento `'Dict' is a reserved word and cannot be used as a name` ed esce con un codice diverso da 0

#### Scenario: assegnazione
- **WHEN** viene compilato un sorgente con `o.Dict := 1`
- **THEN** il compilatore riporta un errore di sintassi

#### Scenario: membro di classe
- **WHEN** viene compilato un sorgente con una classe che dichiara `func int Dict()`
- **THEN** il compilatore riporta un errore di sintassi

### Requirement: Dict non elenca i nomi local
Su un'istanza, su una classe e su un modulo `Dict` SHALL NOT contenere i nomi dichiarati `local`
(attributi, metodi, variabili, costanti, func e proc), propri o ereditati, anche quando `Dict` e'
letto dal codice della classe o del modulo stesso (`this.Dict`, `thismodule.Dict`).

#### Scenario: istanza
- **WHEN** si esegue `class C`, `var int a`, `var int b local`, `proc p() local`, `end`, `end`, `? C().Dict.Len`, `? C().Dict[0]`
- **THEN** stampa `1` e poi `a`

#### Scenario: modulo
- **WHEN** il modulo `q1` dichiara `var int x local`, `var int y`, e il programma esegue `import q1`, `? q1.Dict.Len`
- **THEN** stampa `1`
