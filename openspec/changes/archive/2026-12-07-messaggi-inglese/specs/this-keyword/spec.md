# Spec Delta

## MODIFIED Requirements

### Requirement: this.nome accede ai membri dell'istanza
`this.nome` e `this.nome := valore` in un metodo SHALL leggere e assegnare il membro
dell'istanza con le regole dell'accesso qualificato a un'istanza (metodi legati, promozione
int -> float, `--typecheck`, stessi errori per un nome assente). `this.m(...)` SHALL chiamare
il metodo sull'istanza.

#### Scenario: campo coperto da un parametro
- **WHEN** `class P` dichiara `var int x := 0` e `proc set(int x)` con `this.x := x`, e il programma esegue `var any p := P()`, `p.set(9)` e `? p.x`
- **THEN** stampa `9`

#### Scenario: chiamata di un altro metodo
- **WHEN** `class P` dichiara `func int uno()` che restituisce `1` e `func int due()` con `result := this.uno()+1`, e il programma stampa `P().due()`
- **THEN** stampa `2`

#### Scenario: override visto tramite this
- **WHEN** `class B` dichiara `func str nome()` che restituisce `"B"` e `func str chi()` con `result := this.nome()`, `class D(B)` ridefinisce `nome()` restituendo `"D"`, e il programma stampa `D().chi()`
- **THEN** stampa `D`

#### Scenario: promozione su un campo float
- **WHEN** `class P` dichiara `var float f := 0.5` e `proc p()` con `this.f := 2`, e il programma esegue il metodo e stampa `f` dell'istanza
- **THEN** stampa `2.0`

#### Scenario: assegnamento rifiutato
- **WHEN** con `--typecheck` `class P` dichiara `var int x := 0` e un suo metodo esegue `this.x := "a"`
- **THEN** l'esecuzione fallisce con `x: value a is not compatible with type int`

#### Scenario: membro assente
- **WHEN** un metodo di `class P`, che non ha `k`, esegue `? this.k`
- **THEN** l'esecuzione fallisce con lo stesso messaggio di `p.k` su un'istanza di `P`
