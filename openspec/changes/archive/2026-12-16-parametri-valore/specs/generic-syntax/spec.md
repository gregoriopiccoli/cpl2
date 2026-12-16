# Spec Delta

## MODIFIED Requirements

### Requirement: Parametri di tipo
Una `func`, una `proc` e una `class` SHALL poter dichiarare, subito dopo la parola chiave, una
lista non vuota di parametri tra `[` e `]`, separati da virgole, ciascuno un nome (un parametro di
tipo) oppure un tipo seguito da un nome (un parametro valore, change parametri-valore):
`func [T1, T2] int f()`, `proc [T] p()`, `class [T] C`, `class [T, int dim] vector`,
`func [int n] int f()`; anche con un tipo `with`.

#### Scenario: due parametri su una func
- **WHEN** si compila un sorgente con `func [T1, T2] int fff()`, `result := 0`, `end`
- **THEN** il compilatore termina con codice d'uscita 0

#### Scenario: lista vuota
- **WHEN** si compila `proc [] p()`, `end`
- **THEN** il compilatore segnala un errore di sintassi e il codice d'uscita è diverso da 0

#### Scenario: parametri valore mescolati
- **WHEN** si compila `class [T, int dim, U<ord>, m.colore c, str! s] vector`, `end`
- **THEN** il compilatore termina con codice d'uscita 0

#### Scenario: un parametro valore non ha vincoli
- **WHEN** si compila `proc [int n<ord>] p()`, `end`
- **THEN** il compilatore segnala un errore di sintassi

## ADDED Requirements

### Requirement: Argomenti letterali di un generico istanziato
Dove si scrivono gli argomenti di un generico istanziato (in un tipo, in un'espressione, in una base
o conformità) SHALL essere ammesso al posto di un tipo anche un letterale: un intero, anche preceduto
da `-`, una stringa, `true`, `false`, una data `#...#`. Un'espressione calcolata (`n+1`) non è
ammessa. Gli interi seguono le regole dei letterali (`integer constant out of range`) e le date
quelle delle costanti data (`invalid date`).

#### Scenario: letterali in un tipo
- **WHEN** si compila `var vector[int, 10] a`, `var vector[int, -1] b`, `var w["a", true, #2026-12-16#] c`
- **THEN** il compilatore termina con codice d'uscita 0

#### Scenario: letterali in un'espressione
- **WHEN** si compila `var any x := vector[int, 10]()`, `var any y := f[10]()`, `var any z := f[10, int]`
- **THEN** il compilatore termina con codice d'uscita 0

#### Scenario: espressione calcolata
- **WHEN** si compila `var vector[int, n+1] a`
- **THEN** il compilatore segnala un errore di sintassi

#### Scenario: data non valida
- **WHEN** si compila `var w[#2026-02-30#] a`
- **THEN** il compilatore scrive `invalid date: #2026-02-30#` e il codice d'uscita è 1
