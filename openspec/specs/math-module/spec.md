# math-module Specification

## Purpose
Il modulo nativo puro `math`: le costanti `Pi`, `E`, `Inf` e le funzioni matematiche principali
(esponenziali, potenze, trigonometria, numeri, arrotondamenti verso `int`, classificazione), con i
tipi dei risultati e gli errori di dominio.

## Requirements

### Requirement: math è un modulo nativo
`import math` SHALL dare il modulo nativo `math`, scritto in C++, con le regole di ogni modulo nativo:
si usa solo dopo l'`import`, ha la precedenza su un file `math.pcd`, i suoi nomi non si assegnano.

#### Scenario: una funzione del modulo
- **WHEN** un programma esegue `import math` e `? math.Sqrt(16.0)`
- **THEN** stampa `4.0`

#### Scenario: senza import
- **WHEN** un programma esegue `? math.Sqrt(16.0)` senza `import math`
- **THEN** è un errore a runtime di nome non trovato

### Requirement: Le costanti Pi, E e Inf
Il modulo SHALL avere le costanti `float` `Pi` (pi greco), `E` (la base dei logaritmi naturali) e
`Inf` (l'infinito positivo). Assegnarle SHALL essere l'errore dei nomi di un modulo nativo.

#### Scenario: Pi
- **WHEN** si esegue `? math.Arctan(1.0) * 4.0 = math.Pi`
- **THEN** stampa `true`

#### Scenario: assegnare una costante
- **WHEN** si esegue `math.Pi := 3.0` in un `try`
- **THEN** è l'errore `math: names of a native module cannot be assigned`

### Requirement: Le funzioni reali danno un float
`Exp`, `Ln`, `Log(x, base:=10.0)`, `Log2`, `Sqrt`, `Cbrt`, `Hypot(x, y)`, `Sin`, `Cos`, `Tan`,
`Arcsin`, `Arccos`, `Arctan`, `Arctan2(y, x)`, `Sinh`, `Cosh`, `Tanh`, `Radians`, `Degrees` SHALL
prendere argomenti `float` (un `int` si promuove) e dare un `float`. `Ln` e' il logaritmo naturale,
`Log` quello in base 10 o in `base`.

#### Scenario: int promosso
- **WHEN** si esegue `? math.Sqrt(9), " ", math.Exp(0), " ", math.Log(1000), " ", math.Log2(8)`
- **THEN** stampa `3.0 1.0 3.0 3.0`

#### Scenario: argomento non numerico
- **WHEN** si esegue `math.Sin("a")` in un `try`
- **THEN** è un errore di tipo sul parametro `x` di `Sin`

### Requirement: Sqr, Abs, Min, Max e Clamp restano interi con argomenti interi
`Sqr(x)` (il quadrato), `Abs(x)`, `Min(a, b)`, `Max(a, b)` e `Clamp(x, low, high)` SHALL dare un `int`
se gli argomenti sono tutti `int` e un `float` altrimenti. Un risultato intero fuori dall'intervallo
SHALL essere l'errore `integer overflow`. `Clamp` con `low > high` SHALL essere l'errore
`Clamp: low is greater than high`.

#### Scenario: interi e float
- **WHEN** si esegue `? math.Sqr(3), " ", math.Sqr(1.5), " ", math.Abs(-4), " ", math.Max(2, 3.5), " ", math.Clamp(15, 0, 10)`
- **THEN** stampa `9 2.25 4 3.5 10`

#### Scenario: overflow
- **WHEN** si esegue `math.Sqr(4000000000)` in un `try`
- **THEN** è l'errore `integer overflow`

### Requirement: Pow resta intero con esponente intero non negativo
`Pow(base, exponent)` SHALL dare un `int` quando `base` e `exponent` sono `int` e `exponent >= 0`
(`Pow(0, 0)` e' `1`, un risultato fuori intervallo e' `integer overflow`), e un `float` altrimenti.

#### Scenario: potenze
- **WHEN** si esegue `? math.Pow(2, 10), " ", math.Pow(2, -1), " ", math.Pow(4.0, 0.5)`
- **THEN** stampa `1024 0.5 2.0`

### Requirement: Un argomento fuori dal dominio è un errore
Un risultato `nan` da argomenti che non sono `nan` SHALL essere l'errore a runtime
`<Nome>: argument out of domain: <x>` (con piu' argomenti `<Nome>: arguments out of domain: <x>, <y>`).
Un argomento `nan` SHALL dare `nan` senza errore.

#### Scenario: radice di un negativo
- **WHEN** si esegue `math.Sqrt(-1)` in un `try`
- **THEN** è l'errore `Sqrt: argument out of domain: -1.0`

#### Scenario: arcoseno
- **WHEN** si esegue `math.Arcsin(2.0)` in un `try`
- **THEN** è l'errore `Arcsin: argument out of domain: 2.0`

### Requirement: Un risultato infinito segue IEEE
Un risultato infinito da argomenti finiti SHALL essere `inf` o `-inf`, senza errore, come la
divisione fra `float`.

#### Scenario: Ln di zero ed Exp grande
- **WHEN** si esegue `? math.IsInf(math.Ln(0.0)), " ", math.Ln(0.0) < 0.0, " ", math.IsInf(math.Exp(1000.0))`
- **THEN** stampa `true true true`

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

### Requirement: Sign, Gcd e Lcm
`Sign(x)` SHALL dare `-1`, `0` o `1` (`int`; un `nan` e' l'errore di `Floor`). `Gcd(a, b)` e
`Lcm(a, b)` SHALL prendere `int` e dare il massimo comun divisore (non negativo, `Gcd(0, 0)` e' `0`)
e il minimo comune multiplo (non negativo, `integer overflow` se non entra).

#### Scenario: interi
- **WHEN** si esegue `? math.Sign(-2.5), " ", math.Gcd(12, 18), " ", math.Lcm(4, 6)`
- **THEN** stampa `-1 6 12`

### Requirement: IsNan, IsInf e IsFinite
`IsNan(x)`, `IsInf(x)` (vero per `inf` e `-inf`) e `IsFinite(x)` SHALL dare un `bool`.

#### Scenario: classificazione
- **WHEN** si esegue `? math.IsNan(0.0 / 0.0), " ", math.IsInf(math.Inf), " ", math.IsFinite(1)`
- **THEN** stampa `true true true`

### Requirement: Le funzioni di math sono pure
Le funzioni di `math` SHALL essere pure, tranne `Rand` e `Randomize`: si chiamano in una func `pure`, in un `pre`/`post`/`assert`
e in una legge.

#### Scenario: in una func pura
- **WHEN** si esegue `func float diagonale(float a) pure`, `result := math.Sqrt(2.0) * a`, `end` e `? diagonale(1.0) > 1.41`
- **THEN** stampa `true`

#### Scenario: Rand in una func pura
- **WHEN** una func `pure` esegue `result := math.Rand(3)`
- **THEN** e' l'errore `Rand is not pure`

### Requirement: I nomi del vecchio cpl
Il modulo SHALL avere anche i nomi `ArcSin`, `ArcCos`, `ArcTan` e `PI`, con i valori di `Arcsin`, `Arccos`, `Arctan` e `Pi`. Un errore SHALL portare il nome chiamato.

#### Scenario: stesso valore
- **WHEN** si esegue `? math.PI = math.Pi, " ", math.ArcSin(1) = math.Arcsin(1)`
- **THEN** stampa `true true`

#### Scenario: errore
- **WHEN** si esegue `math.ArcSin(2)` in un `try`
- **THEN** e' l'errore `ArcSin: argument out of domain: 2.0`

### Requirement: Power e Root
`Power(base, exponent)` SHALL dare `base` elevata a `exponent`, `Root(base, exponent)` `base` elevata a `1/exponent`, sempre come `float`, con le regole di dominio e di infinito delle altre funzioni.

#### Scenario: risultati
- **WHEN** si esegue `? math.Power(2, 10), " ", math.Root(81, 4)`
- **THEN** stampa `1024.0 3.0`

#### Scenario: radice di un negativo
- **WHEN** si esegue `math.Root(-8, 3)` in un `try`
- **THEN** e' l'errore `Root: arguments out of domain: -8.0, 3.0`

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
