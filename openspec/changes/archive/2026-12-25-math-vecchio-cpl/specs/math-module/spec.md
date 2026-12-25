## ADDED Requirements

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
