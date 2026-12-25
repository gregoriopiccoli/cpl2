## ADDED Requirements

### Requirement: Il risultato di Rand
`verify` SHALL sapere che `math.Rand(n)` da' un `int` fra `0` e `n - 1`, dare l'obbligo `pre of math.Rand` (`n >= 1`) e non dimenticare niente del programma dopo una chiamata a `Rand` o `Randomize`.

#### Scenario: indice casuale
- **WHEN** si verifica `a[math.Rand(a.Len)]` con `pre a.Len > 0`
- **THEN** `pre of math.Rand` e `index` sono `proved`

## MODIFIED Requirements

### Requirement: Obblighi aritmetici
Ogni `+`, `-`, `*`, meno unario e `div` fra interi, e l'incremento `FOR_NEXT` di un `for`,
SHALL dare un obbligo `overflow` (il risultato sta in `-9223372036854775808..9223372036854775807`,
la semantica di `interi-64-bit` e `interi-senza-trabocco`), e ogni `/`,
`div` e `mod` fra interi un obbligo `division by zero`.

#### Scenario: meno unario del minimo
- **WHEN** si verifica `func int ass(int! x)` con `post result >= 0` e il corpo `if x < 0` `result := -x` `else` `result := x` `end`
- **THEN** l'obbligo `overflow` di `-x` è `refuted` con `counterexample: x = -9223372036854775808` e il `post` è `proved`

#### Scenario: il pre lo esclude
- **WHEN** la stessa funzione ha `pre x > -9223372036854775808`
- **THEN** tutti i suoi obblighi sono `proved`

#### Scenario: divisione
- **WHEN** si verifica `func int dividi(int! a, int! b)` con il corpo `result := a div b`
- **THEN** `division by zero` è `refuted` con `b = 0` e `overflow` è `refuted` con `a = -9223372036854775808, b = -1`

#### Scenario: incremento di un for
- **WHEN** si verifica `proc fo(int! n)` con `var int i`, `for i := 0 to n`, `end`
- **THEN** il rapporto contiene, alla riga dell'`end`, `overflow not proved` con `possible counterexample: n = 9223372036854775807`

#### Scenario: la barra
- **WHEN** si verifica `func int! media(int! a, int! b)` con il corpo `result := (a + b) / 2`
- **THEN** `/` non ha un obbligo `overflow`, il suo risultato e' un `float` e `type of result` è `refuted`
