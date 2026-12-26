## ADDED Requirements

### Requirement: La riga found ed expected
Un obbligo `type of <x>` o `argument <p> of <f>` confutato o non dimostrato SHALL essere seguito da `  found <T>, expected <U>`: `U` il tipo dello slot, `T` il tipo dei valori che non vanno bene. SHALL NOT comparire se uno dei due non si sa scrivere, se sono uguali o se segue una riga `reason:`. La riga dell'obbligo SHALL restare la stessa.

#### Scenario: una classe
- **WHEN** `Lupo.Mangia(Carne c)` e' chiamato con `Erba()`
- **THEN** sotto `type of c refuted` compare `  found Erba, expected Carne`

#### Scenario: solo nil non va bene
- **WHEN** un parametro `int x` e' scritto in `var int! y`
- **THEN** compare `  found nil, expected int!`

#### Scenario: un letterale
- **WHEN** si verifica `var array[int] a := [1, "x"]`
- **THEN** compare `  found array[int|str], expected array[int]`

### Requirement: Il tipo trovato quando non si conosce
Quando di un valore che non va bene non si conosce il tipo, la riga SHALL dire `found any`. Le classi e gli enum di un altro modulo SHALL avere il nome qualificato.

#### Scenario: un parametro any
- **WHEN** un parametro `any x` e' scritto in `var int n`
- **THEN** compare `  found any, expected int`

#### Scenario: un altro modulo
- **WHEN** `q.mangia(Erba c)` e' chiamata con un `Sasso()` del programma
- **THEN** compare `  found Sasso, expected q.Erba`
