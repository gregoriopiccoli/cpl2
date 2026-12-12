# Spec Delta

## MODIFIED Requirements

### Requirement: I metodi speciali sono metodi normali

`Init`, `Slice` e `Storeslice` SHALL ereditarsi e ridefinirsi come gli altri metodi e SHALL poter
essere chiamati direttamente su un'istanza. Un'istanza costruita con `Init` SHALL stamparsi come
ogni altra istanza della sua classe.

#### Scenario: Init ereditato
- **WHEN** `class D(C)` non dichiara `Init` e `C` ha `proc Init(int x)`, e il programma esegue `? D(3).n`
- **THEN** stampa `3`

#### Scenario: chiamata diretta
- **WHEN** il programma esegue `var any c := C(1)`, poi `c.Init(2)` e `? c.n`
- **THEN** stampa `2`

#### Scenario: stampa dell'istanza
- **WHEN** la classe `C` del modulo `m` ha `Init` e il programma esegue `var any c := C(5)` e `? c`
- **THEN** stampa `<instance of m.C>`
