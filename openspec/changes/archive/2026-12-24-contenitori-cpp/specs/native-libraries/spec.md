## MODIFIED Requirements

### Requirement: Tipi al confine
Parametri e risultato di una func o proc `native` scritta a mano SHALL avere tipo `int`, `float`, `bool` o `str`, con o
senza `!`, scritto direttamente. Ogni altro tipo, un alias, un parametro `@` o variadico SHALL essere l'errore
`native '<f>': parameter '<p>' must be int, float, bool or str`, o `native '<f>': the result must be int,
float, bool or str`.

#### Scenario: un array
- **WHEN** un sorgente dichiara `func int! somma(array[int] a) native`
- **THEN** la compilazione fallisce con `native 'somma': parameter 'a' must be int, float, bool or str`

#### Scenario: nil in un tipo senza !
- **WHEN** `func str Ambiente(str! nome) native` è realizzata restituendo `std::nullopt`
- **THEN** `? sistema.Ambiente("NON_ESISTE") = nil` stampa `true`

## ADDED Requirements

### Requirement: Contenitori al confine di native auto
Parametri e risultato di una func o proc `native auto` SHALL poter avere anche tipo `array[T]` e `dict[T]`, con `T` un tipo
ammesso, con o senza `!` a ogni livello. Un altro tipo SHALL essere l'errore `native '<f>': parameter '<p>' must be
int, float, bool, str, or an array or dict of them`, o lo stesso con `the result`.

#### Scenario: una matrice
- **WHEN** un sorgente dichiara `func float! traccia(array[array[float]]! m) native auto` con il suo corpo
- **THEN** si compila senza errori

#### Scenario: array[any]
- **WHEN** un sorgente dichiara `func int! f(array[any] a) native auto` con il suo corpo
- **THEN** la compilazione fallisce con `native 'f': parameter 'a' must be int, float, bool, str, or an array or dict of them`

### Requirement: Versione 3 dell'interfaccia
Una libreria generata da un modulo in cui la firma di una func o proc `native auto` contiene un array o un dict SHALL
dichiarare la versione 3 dell'interfaccia. Le altre SHALL dichiarare la 1 o la 2, come prima, e le librerie già compilate
con quelle versioni SHALL continuare a funzionare.

#### Scenario: solo contenitori locali
- **WHEN** l'unica func `native auto` di un modulo è `primi(int! n)`, che usa un `array[bool]` locale
- **THEN** la libreria dichiara la versione 2

#### Scenario: una libreria della versione 2
- **WHEN** la libreria di `test/native_v2`, generata con la versione 2, si usa con un interprete che conosce la 3
- **THEN** l'uscita del suo programma non cambia
