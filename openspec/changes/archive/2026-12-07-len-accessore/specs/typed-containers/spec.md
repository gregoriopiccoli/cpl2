# Spec Delta

## MODIFIED Requirements

### Requirement: Costruttore tipizzato

Un tipo `array[E]` o `dict[E]` scritto in un'espressione, o un alias di `array[E]`, SHALL
potersi chiamare per creare un contenitore gia' marcato `E`: `array[E](v1, ..., vn)` con gli
elementi in ordine, `dict[E](k1:v1, ..., kn:vn)` con le coppie. Gli argomenti SHALL essere sempre
gli elementi, mai un contenitore da copiare. Gli elementi seguono le regole di controllo e di
promozione delle scritture.

#### Scenario: Array tipizzato

- **WHEN** viene eseguito `var any a := array[int](1,2,3)` seguito da `? a` e `? (a is array[int])`
- **THEN** l'output e' `[1,2,3]` e poi `true`

#### Scenario: Array vuoto tipizzato

- **WHEN** con `--typecheck` viene eseguito `var any a := array[str]()` seguito da `a.Append(1)`
- **THEN** `Append` fallisce con un errore di tipo

#### Scenario: Dict tipizzato

- **WHEN** viene eseguito `var any d := dict[int]("a":1, "b":2)` seguito da `? d["b"]`
- **THEN** l'output e' `2`

#### Scenario: Elemento incompatibile

- **WHEN** con `--typecheck` viene eseguito `var any a := array[int](1, "x")`
- **THEN** la costruzione fallisce con un errore di tipo

#### Scenario: Promozione nel costruttore

- **WHEN** viene eseguito `? array[float](1, 2)`
- **THEN** l'output e' `[1.0,2.0]`

#### Scenario: Gli argomenti sono elementi

- **WHEN** viene eseguito `var any m := array[array[int]]([1])` seguito da `? m.Len`
- **THEN** l'output e' `1`

#### Scenario: Tramite un alias

- **WHEN** e' dichiarato `type array[int] ia` e viene eseguito `? (ia(1,2) is array[int])`
- **THEN** l'output e' `true`
