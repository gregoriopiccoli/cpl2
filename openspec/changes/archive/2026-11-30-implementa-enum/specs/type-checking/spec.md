# Spec Delta

## ADDED Requirements

### Requirement: I tipi dei parametri si risolvono nel contesto della dichiarazione
Il tipo di un parametro di func/proc/metodo SHALL essere cercato nel contesto in cui la
func/proc e' dichiarata (il modulo, o la classe per un metodo), come ogni altro nome, e non
solo tra i builtin: una classe o un'enum dichiarata prima SHALL poter essere il tipo di un
parametro. Un nome di tipo inesistente SHALL dare un errore a runtime riportato da `main`
(una riga su stderr, exit 1), senza terminazioni anomale.

#### Scenario: parametro con una classe come tipo
- **WHEN** il modulo dichiara `class Px` con `var int x := 1` e `proc p(Px o)` che stampa `o.x`, ed esegue `p(Px())`
- **THEN** stampa `1`

#### Scenario: parametro con un'enum come tipo
- **WHEN** il modulo dichiara `enum alfa a1,a2` e `proc p(alfa v)` che stampa `v`, ed esegue `p(alfa.a2)`
- **THEN** stampa `alfa.a2`

#### Scenario: tipo inesistente
- **WHEN** il modulo dichiara `proc p(Nessuno o)`
- **THEN** l'esecuzione fallisce con `Nessuno name not found` su stderr ed exit 1, senza segfault
