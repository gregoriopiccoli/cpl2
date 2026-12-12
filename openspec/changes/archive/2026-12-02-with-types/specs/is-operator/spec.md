# Spec Delta

## ADDED Requirements

### Requirement: Tipo con with

Un valore SHALL appartenere a un tipo `<base> with <predicato>` se appartiene a `<base>` secondo
le regole di `is` e il predicato vale `true` con `this` legato al valore. Il predicato SHALL
essere valutato sempre, indipendentemente da `--typecheck`/`-c`, e SHALL NOT essere eseguito se
il valore non appartiene al tipo base. Un predicato che non restituisce un `bool` SHALL essere un
errore a runtime, non un `false`.

#### Scenario: Predicato vero
- **WHEN** il programma esegue `type int with this>0 positivo` e poi `? (5 is positivo)`
- **THEN** l'output e' `true`

#### Scenario: Predicato falso
- **WHEN** il programma esegue `type int with this>0 positivo` e poi `? (-1 is positivo)`
- **THEN** l'output e' `false`

#### Scenario: Tipo base non appartenente
- **WHEN** il programma esegue `type int with this>0 positivo` e poi `? ("a" is positivo)`
- **THEN** l'output e' `false` e il predicato non viene eseguito

#### Scenario: nil e tipo base
- **WHEN** il programma esegue `type int with true positivo` e poi `? (nil is positivo)`
- **THEN** l'output e' `false`, perche' `nil` non appartiene a `int` secondo le regole di `is`

#### Scenario: Predicato non booleano
- **WHEN** il programma esegue `? is(5, int with 1)`
- **THEN** l'esecuzione fallisce con un errore a runtime che nomina `with` e `bool`
