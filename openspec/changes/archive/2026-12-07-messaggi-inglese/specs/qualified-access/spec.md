# Spec Delta

## MODIFIED Requirements

### Requirement: STOREX assegna il nome nel contenitore
`STOREX nome` SHALL assegnare il valore in cima alla pila al nome nel contenitore sotto di
esso, lasciando il valore sulla pila, con le regole di `STORE`: promozione int -> float
secondo il tipo dichiarato, check di tipo con `--typecheck`, stessi errori per un nome assente.

#### Scenario: assegnamento a un nome di modulo
- **WHEN** il programma esegue `modq.cont := modq.cont+1` e poi `? modq.cont`
- **THEN** stampa `2`

#### Scenario: promozione su un nome di modulo
- **WHEN** `modq` dichiara `var float f := 0.5` e il programma esegue `modq.f := 3` e poi `? modq.f`
- **THEN** stampa `3.0`

#### Scenario: assegnamento rifiutato
- **WHEN** con `--typecheck` un'istanza ha `var int x` e il programma esegue `p.x := "a"`
- **THEN** l'esecuzione fallisce con `x: value a is not compatible with type int`
