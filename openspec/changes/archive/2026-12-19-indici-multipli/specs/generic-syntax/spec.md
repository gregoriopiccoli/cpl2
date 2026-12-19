## ADDED Requirements

### Requirement: In un'espressione l'istanziazione con piu' argomenti decide sul valore
In un'espressione `g[a1, ..., an]` (n >= 2) SHALL compilare a `MULTISLICE n`: se `g` e' un template
(classe, func o metodo generico) SHALL istanziarlo esattamente come `GENERIC_INST n` (stessi
controlli, stessa cache, stessi messaggi); altrimenti e' l'indicizzazione con piu' indici. Gli
argomenti sono espressioni o tipi che iniziano con una parola riservata; un tipo come `int|str` o `T!`
dopo la virgola si passa con un alias `type`. Nei tipi (`var vector[int, 10] v`) la sintassi non
cambia.

#### Scenario: istanziazione con un letterale
- **WHEN** il modulo dichiara `class [T, int dim] vector` con `var int n := dim` ed esegue `? vector[int, 10]().n`
- **THEN** stampa `10`

#### Scenario: un nome di variabile come argomento
- **WHEN** il modulo dichiara `func [T, U] T primo(T x, U y)` con `result := x`, `type int|str ios` ed esegue `? primo[ios, int]("a", 1)`
- **THEN** stampa `a`

## MODIFIED Requirements

### Requirement: Argomenti letterali di un generico istanziato
Dove si scrivono gli argomenti di un generico istanziato in un tipo (anche in una base o
conformità) SHALL essere ammesso al posto di un tipo anche un letterale: un intero, anche preceduto
da `-`, una stringa, `true`, `false`, una data `#...#`; un'espressione calcolata (`n+1`) non è
ammessa. In un'espressione, con piu' argomenti, ogni argomento SHALL essere un'espressione qualunque
o un tipo che inizia con una parola riservata (indici-multipli). Gli interi seguono le regole dei letterali (`integer constant out of range`) e le date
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

#### Scenario: espressione calcolata in un'espressione
- **WHEN** il modulo dichiara `class [T, int dim] vector` con `var int n := dim` ed esegue `var int n := 3` e `? vector[int, n+1]().n`
- **THEN** stampa `4`
