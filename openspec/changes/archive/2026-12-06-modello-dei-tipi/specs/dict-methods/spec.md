## MODIFIED Requirements

### Requirement: Keys e Values in ordine di chiave

`d.Keys()` SHALL restituire un array nuovo con le chiavi (stringhe) ordinate in ordine
crescente, confrontando le stringhe byte per byte (non in ordine numerico né secondo la lingua).
`d.Values()` SHALL restituire un array nuovo con i valori nell'ordine delle chiavi di `Keys()`.
Modificare gli array restituiti SHALL NOT modificare il dict. L'array di `Keys()` SHALL essere
marcato `array[str]` e quello di `Values()` `array[any]` (vedi `typed-containers`).

#### Scenario: chiavi ordinate
- **WHEN** il programma esegue `var dict[int] d := {"b":2,"c":3,"a":1}` e `? d.Keys()`
- **THEN** stampa `[a,b,c]`

#### Scenario: valori nell'ordine delle chiavi
- **WHEN** il programma esegue `var dict[int] d := {"b":2,"c":3,"a":1}` e `? d.Values()`
- **THEN** stampa `[1,2,3]`

#### Scenario: ordine byte per byte
- **WHEN** il programma esegue `var dict[int] d := {}`, `d[9] := 1`, `d[10] := 2` e `? d.Keys()`
- **THEN** stampa `[10,9]`

#### Scenario: copia indipendente
- **WHEN** il programma esegue `var dict[int] d := {"a":1}`, `var array[str] k := d.Keys()`, `k.Append("z")` e `? d.Len()`
- **THEN** stampa `1`

#### Scenario: Keys e' marcato array di str
- **WHEN** il programma, eseguito con `--typecheck`, esegue `var dict[int] d := {"a":1}`, `var any k := d.Keys()` e `k.Append(1)`
- **THEN** l'esecuzione si ferma con un errore di tipo
