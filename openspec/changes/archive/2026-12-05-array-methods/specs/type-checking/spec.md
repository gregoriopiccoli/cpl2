## ADDED Requirements

### Requirement: La stampa di un tipo mostra any e dict

Stampando un tipo, nelle firme di proc, func e built-in e nei tipi composti, il tipo `any` (o
`?`) SHALL comparire come `any`, non come `nil`, e un tipo dizionario SHALL comparire come
`dict[<tipo>]`. I valori `nil` SHALL continuare a stamparsi `nil`.

#### Scenario: parametro any di una proc
- **WHEN** il programma dichiara `proc p(any x, ? y)` e esegue `? p`
- **THEN** stampa `<proc <modulo>.p(any x, any y) -- pcode>`

#### Scenario: tipi composti
- **WHEN** il programma dichiara `type array[any] t`, `type tuple[int,any] u`, `type any|int w`, `type any not n` e li stampa
- **THEN** stampa `array[any]`, `tuple[int,any]`, `any|int` e `not any`

#### Scenario: tipo dict
- **WHEN** il programma dichiara `type dict[int] d` e esegue `? d`
- **THEN** stampa `dict[int]`

#### Scenario: il valore nil
- **WHEN** il programma esegue `? nil`
- **THEN** stampa `nil`
