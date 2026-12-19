## ADDED Requirements

### Requirement: Il risultato di una func T! non e' nil alla fine
Per una func il cui risultato e' dichiarato con un tipo modellato che esclude `nil` (`int!`, `bool!`,
una classe del modulo `C!`, un genere o un contenitore `T!`), `verify` SHALL dare alla fine del corpo
(dopo i `post`) l'obbligo `type of result` "`result` non e' nil", sulla riga dell'`end`, come fa
l'interprete con `--typecheck`.

#### Scenario: un ramo che non assegna
- **WHEN** `func int! g(bool! b)` assegna `result := 1` solo dentro `if b`
- **THEN** il rapporto contiene, sulla riga dell'`end` di `g`, `type of result refuted` con il controesempio `b = false`

#### Scenario: assegnato sempre
- **WHEN** `func int! sette()` ha il corpo `result := 7`
- **THEN** l'obbligo alla fine non compare (e' sempre vero) o e' `proved`

### Requirement: Il risultato delle chiamate rispetta il tipo dichiarato
Il risultato di una chiamata risolta, e quello della chiamata di un valore il cui tipo e' una func
astratta del modulo, SHALL essere un valore del tipo del risultato dichiarato, e SHALL NOT essere
`nil` quando quel tipo esclude `nil`, perche' l'interprete con `--typecheck` ferma la func chiamata
che finirebbe con `result` nil. Un tipo che accetta `nil` SHALL continuare a dare "un valore del tipo
o nil", salvo quanto dimostrano i riassunti.

#### Scenario: la chiamata di un'astratta int!
- **WHEN** `func int! t1(int! i) abstract` e `func int! t3(int! i, t1 f)` con corpo `result := f(i)`
- **THEN** l'obbligo `type of result` di `t3` e' `proved`

#### Scenario: una chiamata risolta int!
- **WHEN** `func int! uno()` e `func int! usa()` con corpo `result := uno() + 1`
- **THEN** l'obbligo `operand` di `uno() + 1` non compare o e' `proved`
