# Spec Delta

## MODIFIED Requirements

### Requirement: Gli elementi seguono le regole dei contenitori tipizzati
Ogni valore raccolto da un variadico SHALL essere adattato al tipo `T` come un elemento scritto in
un contenitore marcato (promozione int -> float, marcatura dei contenitori aperti) con e senza
`--typecheck`, e sotto `--typecheck` SHALL essere controllato con il messaggio dei contenitori
tipizzati. Il parametro dentro il corpo SHALL avere tipo dichiarato `array[T]` (o `dict[T]`).

#### Scenario: promozione
- **WHEN** il programma dichiara `proc pg(float a ...)` che stampa `a` e chiama `pg(1, 2.5)`
- **THEN** stampa `[1.0,2.5]`

#### Scenario: valore incompatibile sotto check
- **WHEN** il programma, eseguito con `--typecheck`, chiama `pa(1, "x")` con `proc pa(int a ...)`
- **THEN** l'esecuzione fallisce con `array[int]: value x is not compatible with type int`, senza eseguire il corpo

#### Scenario: valore incompatibile nel dict sotto check
- **WHEN** il programma, eseguito con `--typecheck`, chiama `pd(a:="x")` con `proc pd(int d*)`
- **THEN** l'esecuzione fallisce con `dict[int]: value x is not compatible with type int`
