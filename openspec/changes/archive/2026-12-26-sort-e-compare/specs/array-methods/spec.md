## ADDED Requirements

### Requirement: Sort ordina l'array
`a.Sort()` SHALL ordinare gli elementi di `a` sul posto, in modo crescente secondo `<`, e SHALL restituire `a` stesso. I `nil` SHALL stare all'inizio e i `nan` alla fine. Elementi uguali SHALL restare nell'ordine di partenza.

#### Scenario: numeri e nil
- **WHEN** si esegue `var array[int] a := [3, nil, 1, 2]`, `a.Sort()`, `? a`
- **THEN** stampa `[nil,1,2,3]`

#### Scenario: il risultato e' l'array
- **WHEN** si esegue `? {"b": 1, "a": 2}.Keys().Sort().Len`
- **THEN** stampa `2`

#### Scenario: valori che non si confrontano
- **WHEN** si esegue `var any a := [2, 1, "a"]` e `a.Sort()` in un `try`
- **THEN** l'errore e' quello di `<` fra un `int` e una `str`, e `a` e' ancora `[2,1,a]`

### Requirement: Sort con una funzione di confronto
`a.Sort(f)` SHALL usare `f(x, y)`, che torna -1, 0 o 1 quando `x` viene prima, e' uguale o viene dopo `y`, anche per i `nil`. Un altro valore SHALL essere l'errore `Sort: the comparison gave <v>, expected -1, 0 or 1`. Dopo un errore l'array SHALL essere quello di prima.

#### Scenario: ordine inverso
- **WHEN** `rev` dichiara `<Compare[int]>` e torna -1 per `a > b`, e si esegue `[1, 3, 2].Sort(rev)`
- **THEN** il risultato e' `[3,2,1]`

#### Scenario: una differenza
- **WHEN** il confronto torna `a - b` e l'array e' `[1, 9]`
- **THEN** l'esecuzione fallisce con un errore che comincia con `Sort: the comparison gave`

### Requirement: Sort accetta solo confronti dichiarati
L'argomento di `Sort` SHALL essere `nil` o una func che dichiara `<Compare[X]>`, con qualunque opzione dell'interprete. Se l'array e' marcato con elementi di tipo `S`, `S` SHALL essere un sottotipo di `X`.

#### Scenario: firma giusta senza dichiarazione
- **WHEN** `altra(int a, int b)` torna un `int` ma non dichiara `<Compare[int]>`, e si esegue `[1, 2].Sort(altra)`
- **THEN** e' un errore a runtime che nomina `Sort` e `altra`

#### Scenario: una classe base
- **WHEN** `perNome` dichiara `<Compare[Persona]>` e `a` e' un `array[Studente]`, con `Studente` derivata da `Persona`
- **THEN** `a.Sort(perNome)` ordina l'array

### Requirement: Sort su un array costante
`Sort` su un array congelato SHALL essere l'errore `Sort: the value is constant and cannot be modified`.

#### Scenario: const
- **WHEN** si esegue `const array[int] a := [2, 1]` e `a.Sort()`
- **THEN** l'esecuzione fallisce con quell'errore
