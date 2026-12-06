# typed-containers Specification

## Purpose
Array e dict portano con se' il tipo dei propri elementi (per i dict, dei valori): come lo
ricevono, quando e come controllano e promuovono gli elementi scritti, e come si costruisce un
contenitore gia' tipizzato.

## Requirements

### Requirement: Un contenitore porta il tipo dei suoi elementi

Ogni array SHALL avere un tipo degli elementi `E` e ogni dict un tipo dei valori `E`; il tipo
del contenitore SHALL essere `array[E]` o `dict[E]`. Le chiavi di un dict restano stringhe e non
hanno un tipo dichiarato. Un contenitore e' **aperto** finche' non riceve un tipo, **marcato**
dopo; un contenitore marcato non SHALL cambiare piu' tipo.

#### Scenario: Il tipo si vede con is

- **WHEN** viene eseguito `var array[int] a := []` seguito da `? (a is array[int])` e `? (a is array[str])`
- **THEN** l'output e' `true` e poi `false`

### Requirement: Letterali e comprehension nascono aperti

Un letterale array (`[...]`), un letterale dict (`{...}`) e una comprehension SHALL produrre un
contenitore aperto, di tipo `array[any]` o `dict[any]`.

#### Scenario: Letterale in una variabile non tipizzata

- **WHEN** viene eseguito `var any x := [1]` seguito da `x.Append("s")` e `? x`
- **THEN** l'output e' `[1,s]`

### Requirement: La marcatura per assegnazione

Un contenitore aperto assegnato a uno slot di tipo `array[E]`/`dict[E]` (variabile, nome di
modulo, membro, parametro, `result`, elemento o valore di un contenitore marcato) SHALL essere
marcato `E` se e' vuoto oppure se ogni elemento sta in `E`; altrimenti, con `--typecheck`,
l'assegnazione SHALL fallire con un errore di tipo. Uno slot `any` o senza tipo non SHALL
marcarlo; uno slot `array[any]`/`dict[any]` SHALL marcarlo `any`.

#### Scenario: Letterale vuoto

- **WHEN** con `--typecheck` viene eseguito `var array[int] a := []` seguito da `a.Append(1)` e `? a`
- **THEN** l'output e' `[1]`

#### Scenario: Letterale con elementi compatibili

- **WHEN** con `--typecheck` viene eseguito `var array[int] a := [1,2,3]` seguito da `? (a is array[int])`
- **THEN** l'output e' `true`

#### Scenario: Letterale con un elemento incompatibile

- **WHEN** con `--typecheck` viene eseguito `var array[int] a := ["x"]`
- **THEN** l'assegnazione fallisce con un errore di tipo

#### Scenario: Marcatura attraverso un alias

- **WHEN** con `--typecheck` viene eseguito `var any x := []`, `var array[int] a := x` e poi `x.Append("s")`
- **THEN** `Append` fallisce con un errore di tipo, perche' l'array e' ora `array[int]`

#### Scenario: Slot array[any]

- **WHEN** con `--typecheck` viene eseguito `var array[any] b := []`, `var array[int] c := b`
- **THEN** la seconda assegnazione fallisce con un errore di tipo (`b` e' marcato `any`)

#### Scenario: Parametro tipizzato

- **WHEN** e' dichiarata `proc p(array[str] v)` con corpo `v.Append(1)` e con `--typecheck` viene eseguito `p([])`
- **THEN** `Append` fallisce con un errore di tipo

#### Scenario: Contenitori annidati

- **WHEN** con `--typecheck` viene eseguito `var array[array[int]] m := [[1],[2,3]]` seguito da `m[0].Append("x")`
- **THEN** `Append` fallisce con un errore di tipo: anche gli array interni sono marcati `array[int]`

### Requirement: Un contenitore marcato in uno slot

Un contenitore marcato assegnato a uno slot `array[E]`/`dict[E]` SHALL essere accettato se il suo
tipo e' sottotipo del tipo dello slot (vedi `subtyping`), senza esaminare gli elementi; con
`--typecheck` SHALL essere rifiutato altrimenti.

#### Scenario: Marcato in uno slot piu' largo

- **WHEN** con `--typecheck` viene eseguito `var array[int] a := [1]` seguito da `var array[any] b := a`
- **THEN** l'assegnazione e' accettata

#### Scenario: Marcato in uno slot diverso

- **WHEN** con `--typecheck` viene eseguito `var array[int] a := [1]` seguito da `var array[str] b := a`
- **THEN** la seconda assegnazione fallisce con un errore di tipo

### Requirement: Gli elementi scritti si controllano contro il tipo del contenitore

Su un contenitore marcato `E`, `a[i] := x`, `d[k] := x`, `Append`, `Insert` e l'aggiunta di una
comprehension SHALL controllare, con `--typecheck`, che il valore stia in `E`, il tipo
dell'oggetto e non quello del nome usato per raggiungerlo; un valore che non ci sta SHALL far
fallire l'operazione con un errore di tipo che nomina il valore e `E`.

#### Scenario: Scrittura per indice

- **WHEN** con `--typecheck` viene eseguito `var array[int] a := [1]` seguito da `a[0] := "x"`
- **THEN** l'assegnazione fallisce con un errore di tipo

#### Scenario: Scrittura in un dict

- **WHEN** con `--typecheck` viene eseguito `var dict[int] d := {}` seguito da `d["a"] := "x"`
- **THEN** l'assegnazione fallisce con un errore di tipo

#### Scenario: Scrittura tramite un alias covariante

- **WHEN** con `--typecheck` viene eseguito `var array[int] a := [1]`, `var array[any] b := a` e `b.Append("x")`
- **THEN** `Append` fallisce con un errore di tipo, perche' l'oggetto e' `array[int]`

#### Scenario: Senza typecheck

- **WHEN** senza `--typecheck` viene eseguito `var array[int] a := [1]`, `a.Append("x")` e `? a`
- **THEN** l'output e' `[1,x]`

### Requirement: Promozione degli elementi

Un int scritto in un contenitore marcato con un tipo che richiede un float (le regole della
promozione dei nomi in `type-checking`) SHALL essere memorizzato come float, con e senza
`--typecheck`. Lo stesso SHALL valere per gli elementi di un contenitore aperto al momento della
marcatura.

#### Scenario: Append di un int in un array di float

- **WHEN** viene eseguito `var array[float] a := []` seguito da `a.Append(1)` e `? a`
- **THEN** l'output e' `[1.0]`

#### Scenario: Marcatura di un letterale con int

- **WHEN** viene eseguito `var array[float] a := [1, 2.5]` seguito da `? a`
- **THEN** l'output e' `[1.0,2.5]`

### Requirement: La marcatura avviene anche senza typecheck

Senza `--typecheck` la marcatura SHALL avvenire con le stesse regole, promozione compresa, ma
nessuna assegnazione e nessuna scrittura SHALL fallire per il tipo: un contenitore aperto con
elementi incompatibili SHALL essere marcato comunque.

#### Scenario: Marcatura senza controllo

- **WHEN** senza `--typecheck` viene eseguito `var array[int] a := ["x"]` seguito da `? a` e `? (a is array[int])`
- **THEN** l'output e' `[x]` e poi `true`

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

- **WHEN** viene eseguito `var any m := array[array[int]]([1])` seguito da `? m.Len()`
- **THEN** l'output e' `1`

#### Scenario: Tramite un alias

- **WHEN** e' dichiarato `type array[int] ia` e viene eseguito `? (ia(1,2) is array[int])`
- **THEN** l'output e' `true`

### Requirement: I contenitori prodotti dai built-in sono marcati

Un array o un dict restituito da un metodo built-in SHALL essere marcato con il tipo del
risultato dichiarato nella firma del metodo: `Keys()` `array[str]`, `Values()` e `ToArray()`
`array[any]`.

#### Scenario: Keys marcato

- **WHEN** con `--typecheck` viene eseguito `var dict[int] d := {"a":1}`, `var any k := d.Keys()` e `k.Append(1)`
- **THEN** `Append` fallisce con un errore di tipo

### Requirement: Le tuple non sono marcate

Le tuple, immutabili, SHALL NOT portare un tipo degli elementi: il loro tipo SHALL essere
calcolato dagli elementi, posizione per posizione.

#### Scenario: Tupla in uno slot tipizzato

- **WHEN** con `--typecheck` viene eseguito `var tuple[int,str] t := |1,"a"|` seguito da `? t`
- **THEN** l'output e' `|1,a|`
