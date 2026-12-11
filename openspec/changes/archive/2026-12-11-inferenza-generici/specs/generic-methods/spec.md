# Spec Delta

## MODIFIED Requirements

### Requirement: Nel corpo la ricorsione passa dall'istanza
In un metodo il nome di un metodo generico senza argomenti di tipo SHALL essere il template legato a
`this`: `m[U](x)` SHALL chiamare la versione di `m` della classe dell'istanza (una derivata può
ridefinirla), `m(x)` SHALL fare lo stesso con gli argomenti di tipo inferiti (capability
`generic-inference`).

#### Scenario: ricorsione con gli argomenti
- **WHEN** si esegue `class C`, `func [U] int conta(array[U] a, int i)`, `if i >= a.Len`, `result := 0`, `else`, `result := 1 + conta[U](a, i + 1)`, `end`, `end`, `end`, `? C().conta[int]([1, 2, 3], 0)`
- **THEN** stampa `3`

#### Scenario: dispatch dinamico
- **WHEN** si esegue `class A`, `func [U] str chi()`, `result := "A"`, `end`, `func [U] str usa()`, `result := chi[U]()`, `end`, `end`, `class B(A)`, `func [U] str chi()`, `result := "B"`, `end`, `end`, `? B().usa[int]()`
- **THEN** stampa `B`

### Requirement: Errori di istanziazione dei metodi
Gli errori di istanziazione SHALL essere quelli delle func generiche con il nome qualificato dalla
classe: numero di argomenti, argomento che non è un tipo, vincolo violato, e quelli dell'inferenza
(`cannot infer U of func <classe>.<m>: ...`). Argomenti di tipo a un metodo non
generico SHALL dare `func <classe>.<m> is not generic`.

#### Scenario: template chiamato
- **WHEN** nel modulo `m` con `class C`, `func [U] U m(U x)`, `result := x`, `end`, `end` si esegue `? C().m(nil)`
- **THEN** su stderr `cannot infer U of func m.C.m: give its type arguments`

#### Scenario: vincolo violato
- **WHEN** nel modulo `m` con `class ord`, `end`, `class C`, `proc [U<ord>] p()`, `end`, `end` si esegue `C().p[int]()`
- **THEN** su stderr `proc m.C.p: int does not satisfy the constraint m.ord of U`

#### Scenario: metodo non generico
- **WHEN** nel modulo `m` con `class C`, `proc q()`, `end`, `end` si esegue `C().q[int]()`
- **THEN** su stderr `proc m.C.q is not generic`
