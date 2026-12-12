# Spec Delta

## MODIFIED Requirements

### Requirement: in un metodo this vale l'istanza
In una func/proc dichiarata in una classe, `this` SHALL valere l'istanza su cui il metodo e'
stato chiamato. Un metodo ereditato SHALL ricevere l'istanza della classe derivata su cui e'
chiamato.

#### Scenario: restituisce l'istanza
- **WHEN** `class P` dichiara `var int x := 1` e `func any me()` con `result := this`, e il programma esegue `var any p := P()`, `p.x := 5` e `? p.me().x`
- **THEN** stampa `5`

#### Scenario: metodo ereditato
- **WHEN** `class B` dichiara `func any me()` con `result := this`, `class D(B)` dichiara `var int k := 3`, e il programma stampa `D().me().k`
- **THEN** stampa `3`

#### Scenario: stampa
- **WHEN** nel modulo `this_kw` un metodo di `class P` con `var int x := 1` esegue `? this`
- **THEN** stampa la stessa riga che stampa `? p` per quell'istanza, `<instance of this_kw.P>`
