## ADDED Requirements

### Requirement: Versione 4 dell'interfaccia
Una libreria in cui almeno un corpo `native auto` usa l'interprete SHALL dichiarare la versione 4 dell'interfaccia. Le altre
SHALL dichiarare la 1, la 2 o la 3, come prima. Le librerie già compilate con quelle versioni SHALL continuare a
funzionare, e la libreria SHALL NOT dipendere dalle classi C++ interne dell'interprete.

#### Scenario: solo calcoli
- **WHEN** si esegue `compiler --native numeri.cpl`
- **THEN** la libreria dichiara la versione 2 e `numeri_native.cpp` è uguale a quello di prima di questa change

#### Scenario: una libreria della versione 3
- **WHEN** la libreria di `test/native_v3`, generata con la versione 3, si usa con un interprete che conosce la 4
- **THEN** l'uscita del suo programma non cambia

## MODIFIED Requirements

### Requirement: Dove si può usare native
In un sorgente senza `builtin module`, `native` e `native ...` SHALL essere ammessi solo per func e proc del modulo, non
generiche; per un metodo o una func generica SHALL essere l'errore `'native' is allowed only for a func or proc of the
module`. `native auto` SHALL essere ammesso anche per metodi e generici. Nella sessione interattiva `native`, in ogni
forma, SHALL essere un errore di compilazione.

#### Scenario: un metodo
- **WHEN** una classe contiene `func int! f() native`
- **THEN** la compilazione fallisce con `'native' is allowed only for a func or proc of the module`

#### Scenario: un metodo native auto
- **WHEN** una classe contiene `func int! f() native auto` con il suo corpo
- **THEN** si compila senza errori

### Requirement: Contenitori al confine di native auto
Parametri e risultato di una func, proc o metodo `native auto` SHALL poter avere qualunque tipo, anche un alias, un'unione,
una classe o un parametro di tipo; i parametri possono essere per referenza (`@`) o variadici.

#### Scenario: una matrice
- **WHEN** un sorgente dichiara `func float! traccia(array[array[float]]! m) native auto` con il suo corpo
- **THEN** si compila senza errori

#### Scenario: array[any]
- **WHEN** un sorgente dichiara `func int! f(array[any] a) native auto` con il corpo `result := a.Len` e si usa la libreria
- **THEN** `f([1, "a"])` è `2`

#### Scenario: una referenza
- **WHEN** `proc p(int@ x) native auto` ha il corpo `x := x + 1` e si chiama `p(@v)`
- **THEN** con e senza la libreria `v` aumenta di 1
