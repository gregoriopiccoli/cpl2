# Spec Delta

## MODIFIED Requirements

### Requirement: Errori di istanziazione
L'istanziazione SHALL fallire a runtime con un numero di argomenti sbagliato, un argomento che
non è un tipo, argomenti di tipo a una func o proc non generica, con i messaggi delle classi
generiche (`func`/`proc` al posto di `class`); senza argomenti di tipo SHALL valere
`generic-inference`. Se la firma fallisce, l'errore SHALL essere quello della dichiarazione e
l'istanziazione SHALL non restare in cache.

#### Scenario: template chiamato
- **WHEN** nel modulo `m` con la `primo` di sopra si esegue `? primo([])`
- **THEN** l'esecuzione termina con codice d'uscita 1 e su stderr `cannot infer T of func m.primo: give its type arguments`

#### Scenario: argomenti in numero sbagliato
- **WHEN** nel modulo `m` con la `primo` di sopra si esegue `? primo[int, str]`
- **THEN** su stderr `func m.primo takes 1 type arguments, got 2`

#### Scenario: argomento che non è un tipo
- **WHEN** nel modulo `m` con `var int k := 5` e la `primo` di sopra si esegue `? primo[k]`
- **THEN** su stderr `func m.primo: 5 is not a type`

#### Scenario: func non generica
- **WHEN** nel modulo `m` con `func int f()`, `result := 1`, `end` si esegue `? f[int]`
- **THEN** su stderr `func m.f is not generic`

#### Scenario: tipo inesistente nella firma
- **WHEN** nel modulo `m` con `proc [T] p(nonce x)`, `end` si esegue `p[int](1)`
- **THEN** su stderr `nonce name not found`
