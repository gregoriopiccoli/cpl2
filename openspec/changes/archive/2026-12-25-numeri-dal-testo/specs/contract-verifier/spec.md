## ADDED Requirements

### Requirement: I risultati di IntVal, FloatVal, Max e Min
`verify` SHALL considerare `nil` possibile il risultato di `IntVal` e `FloatVal`, salvo quando `fallback` non e' `nil`, e SHALL conoscere il valore di `Max` e `Min` fra soli `int`.

#### Scenario: conversione senza fallback
- **WHEN** si verifica `var int! n := IntVal(s)` con `str s`
- **THEN** `type of n` non e' `proved`; con `IntVal(s, 0)` lo e'

#### Scenario: il maggiore
- **WHEN** si verifica `assert Max(a, b) >= a` con `int! a` e `int! b`
- **THEN** l'`assert` e' `proved`

## MODIFIED Requirements

### Requirement: L'aritmetica dei float
Con operandi non nil di cui `verify` sa che sono `float`, o un `float` e un `int`, `+ - * / mod`, il meno
unario e i confronti `= <> < <= > >=` SHALL dare l'obbligo `operand` dimostrato, nessun obbligo
`overflow` né `division by zero`, e un risultato `float` non nil (un `bool` per i confronti). `div`
con un operando `float` SHALL essere un errore certo `operand`.

#### Scenario: sottrazione di float
- **WHEN** si verifica `func float! f(float! a, float! b)` con il corpo `result := a - b`
- **THEN** con `--all` nessun obbligo della riga è `not proved` o `refuted`

#### Scenario: argomento float di un built-in
- **WHEN** il corpo è `result := math.Hypot(a - b, a + b)`
- **THEN** gli obblighi `argument x of math.Hypot` e `argument y of math.Hypot` non sono `not proved`

#### Scenario: mod con un float
- **WHEN** una func esegue `? a mod 2` e poi `? a div 2` con `float! a`
- **THEN** la prima riga non ha obblighi `refuted` né `not proved` e la seconda ha `operand refuted`
