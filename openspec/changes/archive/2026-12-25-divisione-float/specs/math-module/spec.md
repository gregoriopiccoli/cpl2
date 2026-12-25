## ADDED Requirements

### Requirement: Round con un numero di decimali
`Round(x, digits)` SHALL dare un `float`: `x` arrotondato a `digits` decimali (con `digits` negativo alle decine, alle centinaia), sulle cifre con cui `x` si stampa, la meta' lontano da zero. Un `nan` o un infinito resta com'e'. Con `digits` `nil` SHALL valere `Round(x)`.

#### Scenario: decimali
- **WHEN** si esegue `? math.Round(3.14159, 2), " ", math.Round(2.675, 2), " ", math.Round(1234.5, -2), " ", math.Round(7, 2)`
- **THEN** stampa `3.14 2.68 1200.0 7.0`

### Requirement: Rand e Randomize
`Rand(range)` SHALL dare un `int` casuale fra `0` e `range - 1`; con `range < 1` e' l'errore `Rand: range must be >= 1`. `Randomize(seed)` SHALL ricominciare la serie da `seed`, o da un punto casuale senza `seed`. Senza chiamarla la serie parte da un punto casuale.

#### Scenario: la stessa serie
- **WHEN** si esegue due volte `math.Randomize(42)` seguito da `? math.Rand(1000)`
- **THEN** stampa due volte lo stesso numero

#### Scenario: intervallo vuoto
- **WHEN** si esegue `math.Rand(0)` in un `try`
- **THEN** e' l'errore `Rand: range must be >= 1`

## MODIFIED Requirements

### Requirement: Floor, Ceil, Round e Trunc danno un int
`Floor(x)`, `Ceil(x)`, `Round(x)` (la meta' lontano da zero) e `Trunc(x)` SHALL dare un `int`; un argomento `int`
resta lui. Un `nan`, un infinito o un valore fuori da `int` SHALL essere l'errore
`<Nome>: the value does not fit an int: <x>`.

#### Scenario: arrotondamenti
- **WHEN** si esegue `? math.Floor(-2.5), " ", math.Ceil(2.1), " ", math.Round(2.5), " ", math.Round(-2.5), " ", math.Trunc(-2.7)`
- **THEN** stampa `-3 3 3 -3 -2`

#### Scenario: infinito
- **WHEN** si esegue `math.Round(math.Inf)` in un `try`
- **THEN** è un errore `Round: the value does not fit an int: ...`

### Requirement: Le funzioni di math sono pure
Le funzioni di `math` SHALL essere pure, tranne `Rand` e `Randomize`: si chiamano in una func `pure`, in un `pre`/`post`/`assert`
e in una legge.

#### Scenario: in una func pura
- **WHEN** si esegue `func float diagonale(float a) pure`, `result := math.Sqrt(2.0) * a`, `end` e `? diagonale(1.0) > 1.41`
- **THEN** stampa `true`

#### Scenario: Rand in una func pura
- **WHEN** una func `pure` esegue `result := math.Rand(3)`
- **THEN** e' l'errore `Rand is not pure`
