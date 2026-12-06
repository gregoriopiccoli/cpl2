## ADDED Requirements

### Requirement: Gli elementi aggiunti seguono il tipo dell'array

`Append` e `Insert` su un array marcato `E` (vedi `typed-containers`) SHALL promuovere a float un
int quando `E` richiede un float e, con `--typecheck`, SHALL fallire con un errore di tipo se il
valore non sta in `E`, senza modificare l'array. Su un array aperto SHALL aggiungere qualunque
valore.

#### Scenario: elemento di altro tipo con typecheck
- **WHEN** il programma, eseguito con `--typecheck`, esegue `var array[int] a := [1]` e `a.Append("x")`
- **THEN** l'esecuzione si ferma con un errore di tipo e l'array resta `[1]`

#### Scenario: elemento di altro tipo senza typecheck
- **WHEN** il programma, eseguito senza `--typecheck`, esegue `var array[int] a := [1]`, `a.Append("x")` e `? a`
- **THEN** stampa `[1,x]`

#### Scenario: Insert in un array di float
- **WHEN** il programma esegue `var array[float] a := [2.5]`, `a.Insert(0, 1)` e `? a`
- **THEN** stampa `[1.0,2.5]`

#### Scenario: array aperto
- **WHEN** il programma, eseguito con `--typecheck`, esegue `var any a := [1]`, `a.Append("x")` e `? a`
- **THEN** stampa `[1,x]`

## REMOVED Requirements

### Requirement: Gli elementi aggiunti non si controllano rispetto al tipo dell'array
**Reason**: Gli array portano il tipo degli elementi (`typed-containers`): un array marcato
controlla e promuove ogni elemento scritto, anche con `Append`/`Insert`.
**Migration**: Per un array che deve accettare qualunque valore dichiarare `array[any]`, oppure
usare un nome `any`/senza tipo, che lascia l'array aperto.
