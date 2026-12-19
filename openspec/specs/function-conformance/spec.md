# function-conformance Specification

## Purpose
Permette di dichiarare che una funzione implementa una funzione astratta, con la firma controllata,
cosi' che i test delle leggi dell'astratta si applichino all'implementazione.

## Requirements

### Requirement: Una funzione dichiara l'astratta che implementa
Una func o proc SHALL poter dichiarare `<f>` dopo i parametri, come le classi: `func float
euclidea(point x, point y) <distance>`. `f` SHALL essere una func o proc astratta; altrimenti la
dichiarazione SHALL fallire con `func <m>.euclidea: <m>.distance is not an abstract func or proc`.
L'implementazione si chiama come una funzione qualunque.

#### Scenario: implementazione dichiarata
- **WHEN** viene eseguito un modulo con `func float distance(point x, point y) pure abstract`, `func float euclidea(point x, point y) <distance> pure` con corpo `result := 0.0`, e `? euclidea(point(), point())`
- **THEN** viene stampato `0.0` e il programma termina con codice 0

#### Scenario: l'astratta non e' astratta
- **WHEN** viene eseguito un modulo con `func int g()` (con corpo) e `func int h() <g>` (con corpo)
- **THEN** l'esecuzione fallisce con `func m.h: m.g is not an abstract func or proc` sulla riga di `h`

### Requirement: Un'astratta e' un tipo nominale
Una func o proc astratta SHALL poter essere usata come tipo (di un parametro, di una variabile, in
`is` e `switch type`). Il tipo SHALL contenere l'astratta stessa e le func/proc che dichiarano di
implementarla con `<f>`, anche attraverso un'altra astratta che la implementa, e `nil` con le regole
degli altri tipi; SHALL NOT contenere una funzione che ha solo la firma giusta. Come ogni tipo, nelle
assegnazioni e nei parametri si controlla con `--typecheck`.

#### Scenario: una funzione che non implementa l'astratta
- **WHEN** con `--typecheck` viene eseguito un modulo con `func int t1(int i) abstract`, `func int applica(int i, t1 f)` e `func int t4(int i)` (con corpo, senza `<t1>`), e la chiamata `applica(1, t4)`
- **THEN** l'esecuzione fallisce con `f: value <func int m.t4(int i) -- pcode> is not compatible with type <func int m.t1(int i) -- pcode>`

#### Scenario: is con un'astratta
- **WHEN** `t2` dichiara `<t1>` e `t4` no
- **THEN** `(t2 is t1)` vale `true` e `(t4 is t1)` vale `false`

### Requirement: La firma dell'implementazione
La firma dell'implementazione SHALL essere un sottotipo di quella dell'astratta, con le regole del
sottotipo tra firme (parametri controvarianti, risultato covariante, una func al posto di una proc,
non il contrario). Altrimenti la dichiarazione SHALL fallire con `func <m>.<f>: its signature does
not fit <m>.<astratta>`.

#### Scenario: firma incompatibile
- **WHEN** `distance` e' `func float distance(point x, point y) abstract` e viene dichiarata `func float d1(point x) <distance>` (con corpo)
- **THEN** l'esecuzione fallisce con `func m.d1: its signature does not fit m.distance`

### Requirement: Un'astratta pura vuole un'implementazione pura
Se l'astratta e' `pure`, l'implementazione SHALL essere `pure`; altrimenti la dichiarazione SHALL
fallire con `func <m>.<f>: <m>.<astratta> is pure, so its implementation must be pure`.

#### Scenario: implementazione non pura
- **WHEN** `distance` e' `pure abstract` e viene dichiarata `func float d2(point x, point y) <distance>` senza `pure`
- **THEN** l'esecuzione fallisce con `func m.d2: m.distance is pure, so its implementation must be pure`
