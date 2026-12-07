# exceptions Specification

## Purpose
Eccezioni: `try`/`catch`/`finally` per prendere gli errori e fare pulizia, `raise` per lanciare
qualsiasi valore con un messaggio opzionale.

## Requirements

### Requirement: try e catch prendono un'eccezione
In `try <corpo> catch (T1 e1) <c1> ... end`, un'eccezione nel corpo (anche dentro chiamate annidate
a qualsiasi profondità) SHALL interrompere il corpo e passare al primo `catch` il cui tipo contiene
l'eccezione; il programma prosegue dopo il blocco. Senza eccezioni i `catch` non si eseguono. Le
istruzioni del corpo già eseguite restano eseguite.

#### Scenario: errore a runtime preso
- **WHEN** il programma esegue `try`, `? 1 div 0`, `? "non stampato"`, `catch (error e)`, `? "preso: ", e.Message()`, `end`, `? "dopo"`
- **THEN** stampa `preso: divisione intera per zero` e poi `dopo`

#### Scenario: eccezione da una chiamata annidata
- **WHEN** `proc b()` esegue `raise("da b")`, `proc a()` chiama `b()`, e il programma chiama `a()` dentro un `try` con `catch (str s)` che stampa `s`
- **THEN** stampa `da b`

#### Scenario: nessuna eccezione
- **WHEN** il corpo del `try` stampa `1` senza errori e il `catch` stampa `2`
- **THEN** stampa solo `1`

#### Scenario: un try dentro un ciclo
- **WHEN** un `for i:=1 to 3` contiene un `try` con `raise(i)` e `catch (int n)` che stampa `n`
- **THEN** stampa `1`, `2`, `3` e il ciclo prosegue normalmente

### Requirement: Scelta del catch per tipo
I `catch` SHALL essere provati nell'ordine scritto; un `catch (T e)` prende l'eccezione se il suo
valore sta in `T` con le regole di `is` (classi derivate e conformi incluse). `catch (error e)`
SHALL prendere ogni eccezione. Se nessun `catch` la prende, l'eccezione SHALL proseguire verso
l'esterno dopo l'eventuale `finally`.

#### Scenario: primo catch adatto
- **WHEN** il corpo esegue `raise(5)` e i catch sono, in ordine, `catch (str s)`, `catch (int n)`, `catch (any a)`, ciascuno con una stampa diversa
- **THEN** si esegue solo quello di `catch (int n)`

#### Scenario: classe derivata
- **WHEN** `class Base` e `class Derivata(Base)` esistono, il corpo esegue `raise(Derivata())` e il catch è `catch (Base b)`
- **THEN** il catch prende l'eccezione

#### Scenario: nessun catch adatto
- **WHEN** un `try` interno con solo `catch (str s)` riceve `raise(5)` dentro un `try` esterno con `catch (int n)` che stampa `n`
- **THEN** stampa `5` dal catch esterno

### Requirement: La variabile del catch
`catch (T e)` SHALL dichiarare `e` nel contesto corrente con il tipo `T` e il valore preso; se il
`catch` si esegue di nuovo (in un ciclo) o un altro `catch` usa lo stesso nome, `e` SHALL essere
riassegnata con il nuovo valore e il nuovo tipo, senza `name already in context`. Dopo il blocco `e`
resta visibile con l'ultimo valore. Per `catch (error e)` il valore è l'`error`; per ogni altro tipo è il valore lanciato
(per un errore a runtime, l'`error` stesso).

#### Scenario: due catch con lo stesso nome
- **WHEN** in un ciclo un `try` lancia alternativamente `raise("a")` e `raise(1)` con `catch (str e)` e `catch (int e)` che stampano `e`
- **THEN** stampa i valori senza errori

### Requirement: Il catch non sovrascrive una variabile non sua
Se `e` è già dichiarata nel contesto corrente da altro che un `catch` (`var`, parametro, import, ...),
`catch (T e)` SHALL fallire con `name already in context` senza toccarla; una `var e` dopo un `catch`
con lo stesso nome allo stesso livello SHALL fallire allo stesso modo.

#### Scenario: catch su una variabile dichiarata con var
- **WHEN** il programma dichiara `var array[int] e := []` e poi un `try` interno con `raise(1)` e `catch (int e)` sta dentro un `try` esterno con `catch (error x)` che stampa `x.Message()` e poi `e`
- **THEN** stampa `name already in context` e poi `[]`

#### Scenario: var dopo un catch con lo stesso nome
- **WHEN** dopo un blocco con `catch (int e)` eseguito il programma esegue `var int e := 1`
- **THEN** è l'errore `name already in context`

### Requirement: finally si esegue sempre
Il blocco `finally` SHALL eseguirsi dopo il corpo terminato normalmente, dopo un `catch` terminato
normalmente, e quando l'eccezione non è presa o nasce dentro un `catch`; in questi due ultimi casi,
finito il `finally`, l'eccezione SHALL proseguire verso l'esterno. Un'eccezione nel `finally`
SHALL sostituire quella in sospeso.

#### Scenario: uscita normale
- **WHEN** il programma esegue `try`, `? "corpo"`, `finally`, `? "fine"`, `end`
- **THEN** stampa `corpo` e `fine`

#### Scenario: eccezione non presa
- **WHEN** un `try` con solo `finally` (che stampa `pulizia`) riceve `raise("x")`, dentro un `try` esterno con `catch (str s)` che stampa `s`
- **THEN** stampa `pulizia` e poi `x`

#### Scenario: eccezione nel catch
- **WHEN** il `catch` esegue `raise("dal catch")` e il `finally` stampa `pulizia`, il tutto dentro un `try` esterno che stampa il valore preso
- **THEN** stampa `pulizia` e poi `dal catch`

#### Scenario: eccezione nel finally
- **WHEN** il corpo esegue `raise("primo")` senza catch adatto e il `finally` esegue `raise("secondo")`, dentro un `try` esterno che stampa il valore preso
- **THEN** stampa `secondo`

### Requirement: raise con un valore
`raise(v)` SHALL lanciare un'eccezione con valore `v` (qualsiasi valore, anche `nil`) e messaggio
il `print()` di `v`; `raise(v, m)` con messaggio il `print()` di `m`. La posizione (`Module()`,
`Line()`) è quella del `raise`. `raise(e)` con `e` un `error` SHALL rilanciare quell'`error`
invariato.

#### Scenario: valore e messaggio
- **WHEN** il corpo esegue `raise(404, "non trovato")` e il catch è `catch (error e)` che stampa `e.Value()`, `e.Message()` e `e.Line()`
- **THEN** stampa `404`, `non trovato` e la riga del `raise`

### Requirement: raise senza argomenti
`raise` senza argomenti SHALL rilanciare l'eccezione del `catch` più interno che si sta
eseguendo; scritto fuori da un `catch` SHALL essere un errore di compilazione `'raise' without a
value outside a catch`.

#### Scenario: rilancio
- **WHEN** un `catch (int n)` interno esegue `raise` e un `catch (int m)` esterno stampa `m`
- **THEN** stampa il valore originale

#### Scenario: raise nudo fuori da un catch
- **WHEN** si compila `raise` a livello di modulo fuori da un `catch`
- **THEN** il compilatore segnala `'raise' without a value outside a catch`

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
- **THEN** il messaggio è quello di prima: `<modulo>:<riga>: divisione intera per zero`

### Requirement: try senza catch né finally
Il compilatore SHALL rifiutare un `try` senza `catch` e senza `finally`: `'try' needs a catch or
a finally`.

#### Scenario: try vuoto
- **WHEN** si compila `try`, `? 1`, `end`
- **THEN** il compilatore segnala `'try' needs a catch or a finally` ed esce con codice diverso da 0

### Requirement: Nessun costo senza try
Le esecuzioni che non usano `try` SHALL NOT eseguire istruzioni in più per chiamata.

#### Scenario: nessuna istruzione in più
- **WHEN** si misura con callgrind `fib(22)` e un ciclo di chiamate di metodi, prima e dopo la modifica, con lo stesso p-code
- **THEN** il conteggio per chiamata non cresce
