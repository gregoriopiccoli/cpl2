## MODIFIED Requirements

### Requirement: il nome dell'alias si usa come tipo
Un alias SHALL essere accettato in ogni posizione che accetta un tipo: dichiarazione di
variabile, parametro, risultato di una func, elemento di array/dict/tuple, firma di proc/func,
alternativa di un'unione, `T!` (o `T not`) e operando di `is`.

#### Scenario: variabile e parametro
- **WHEN** con `--typecheck` il programma dichiara `type array[int] int_a`, esegue `var int_a x := [1,2]` e chiama `proc p(int_a v)` con `p([3])`
- **THEN** entrambe le assegnazioni sono accettate

#### Scenario: valore incompatibile con il tipo sottostante
- **WHEN** con `--typecheck` il programma dichiara `type array[int] int_a` ed esegue `var int_a x := 5`
- **THEN** l'esecuzione fallisce con `x: il valore 5 non e' compatibile con il tipo array[int]`

#### Scenario: unione e not
- **WHEN** con `--typecheck` il programma dichiara `type int|str u` e `type int not positivo` ed esegue `var u x := "a"` e `var positivo n := nil`
- **THEN** la prima assegnazione e' accettata e la seconda fallisce come per gli altri tipi `T!`

#### Scenario: is e contenitori
- **WHEN** `x` vale `[1,2]` ed e' dichiarato `int_a`, e il programma stampa `? (x is int_a)` e `? ([1,"a"] is int_a)`
- **THEN** stampa `true` e `false`, perche' `is` scende negli elementi come con `array[int]`

### Requirement: il tipo dichiarato puo' essere qualunque forma di tipo
`<tipo>` SHALL accettare tutte le forme oggi accettate dal nonterminale `type`: i tipi di base
(anche `any`/`?`), un nome utente anche qualificato, `array[...]`, `dict[...]`, `tuple[...]`, i
tipi proc/func, un'unione di alternative e `T!` (o `T not`).

#### Scenario: tipi composti
- **WHEN** il programma esegue `type array[int|str] t`, `type tuple[int,str] coppia` e `type (int:str) f`, e stampa `? t`, `? coppia`, `? f`
- **THEN** stampa `array[int|str]`, `tuple[int,str]` e `(int:str)`

#### Scenario: tipo di base
- **WHEN** il programma esegue `type int numero` e `var numero n := 3`
- **THEN** `? n` stampa `3` e `? (n is numero)` stampa `true`
