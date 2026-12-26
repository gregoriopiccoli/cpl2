# comparison-functions Specification

## Purpose
Definire `Compare`, l'astratta generica predefinita con cui una func dichiara di essere una funzione di confronto (per `array.Sort`), e le leggi che un confronto deve rispettare.

## Requirements

### Requirement: Compare e' un'astratta generica predefinita
Ogni modulo SHALL vedere `Compare`, come se fosse dichiarata `func [T] int! Compare(T a, T b) pure abstract`. Una func SHALL dichiararsi un confronto con `<Compare[X]>`, con le regole della conformita' a un'astratta. Un nome `Compare` del programma SHALL nasconderla.

#### Scenario: tipo
- **WHEN** `func int! rev(int a, int b) <Compare[int]> pure` e si valuta `(rev is Compare[int])` e `(rev is Compare[str])`
- **THEN** i risultati sono `true` e `false`

#### Scenario: non pura
- **WHEN** una func dichiara `<Compare[int]>` senza `pure`
- **THEN** la dichiarazione fallisce, perche' `Compare` e' pura

### Requirement: Le leggi di Compare
`Compare` SHALL avere le leggi `valori` (il risultato e' fra -1 e 1), `opposti` (`Compare(a, b) = -Compare(b, a)`) e `transitiva` (se `a` non viene dopo `b` e `b` non viene dopo `c`, `a` non viene dopo `c`), che `test` prova su ogni func che la dichiara.

#### Scenario: un confronto giusto
- **WHEN** si esegue con `-c` `test rev for each [nil, 1, 2, 3]`, con `rev` che mette i `nil` per primi
- **THEN** il test passa

#### Scenario: un confronto sbagliato
- **WHEN** `rotta` torna `1` se `a > b` e altrimenti `0`, e si esegue `test rotta for each [1, 2]`
- **THEN** il test fallisce e nomina la legge `Compare.opposti`
