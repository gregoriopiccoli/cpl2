# Spec Delta

## MODIFIED Requirements

### Requirement: try e catch prendono un'eccezione
In `try <corpo> catch (T1 e1) <c1> ... end`, un'eccezione nel corpo (anche dentro chiamate annidate
a qualsiasi profondità) SHALL interrompere il corpo e passare al primo `catch` il cui tipo contiene
l'eccezione; il programma prosegue dopo il blocco. Senza eccezioni i `catch` non si eseguono. Le
istruzioni del corpo già eseguite restano eseguite.

#### Scenario: errore a runtime preso
- **WHEN** il programma esegue `try`, `? 1 div 0`, `? "non stampato"`, `catch (error e)`, `? "preso: ", e.Message()`, `end`, `? "dopo"`
- **THEN** stampa `preso: integer division by zero` e poi `dopo`

#### Scenario: eccezione da una chiamata annidata
- **WHEN** `proc b()` esegue `raise("da b")`, `proc a()` chiama `b()`, e il programma chiama `a()` dentro un `try` con `catch (str s)` che stampa `s`
- **THEN** stampa `da b`

#### Scenario: nessuna eccezione
- **WHEN** il corpo del `try` stampa `1` senza errori e il `catch` stampa `2`
- **THEN** stampa solo `1`

#### Scenario: un try dentro un ciclo
- **WHEN** un `for i:=1 to 3` contiene un `try` con `raise(i)` e `catch (int n)` che stampa `n`
- **THEN** stampa `1`, `2`, `3` e il ciclo prosegue normalmente

### Requirement: Eccezione non presa
Un'eccezione che esce dal programma senza essere presa SHALL essere riportata come gli errori a
runtime: una riga su stderr `<modulo>:<riga>: <messaggio>` ed exit 1, con la posizione e il
messaggio dell'`error` (per un `raise` la riga del `raise`; un `error` rilanciato conserva la sua
posizione).

#### Scenario: raise non preso
- **WHEN** il programma `m` esegue `raise("guasto")` alla riga 3, fuori da ogni `try`
- **THEN** stderr contiene `m:3: guasto` ed exit è 1

#### Scenario: errore a runtime non preso
- **WHEN** il programma esegue `? 1 div 0` fuori da ogni `try`
- **THEN** il messaggio è quello di prima: `<modulo>:<riga>: integer division by zero`
