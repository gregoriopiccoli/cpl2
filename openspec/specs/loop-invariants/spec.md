# loop-invariants Specification

## Purpose
Definisce l'invariante di ciclo: un predicato scritto in testa al corpo di un ciclo, vero ogni volta
che si valuta la condizione del ciclo, controllato a runtime e usato da `verify` per ragionare sui
cicli.

## Requirements

### Requirement: Dichiarare un invariante di ciclo
`invariant <cond>` e `invariant <cond> : <msg>` SHALL essere ammessi in testa al corpo di `while`,
`for`, `for each` e `repeat`: dopo la riga del ciclo e prima di ogni altra istruzione (righe vuote e
commenti ammessi; piu' invarianti di seguito). La condizione SHALL essere un contesto puro. Altrove
(dopo un'altra istruzione del corpo, a livello di modulo, nel corpo di una func, in un `if`) SHALL
essere l'errore di compilazione `'invariant' must be at the start of a loop body or in a class body`.

#### Scenario: dopo un'istruzione
- **WHEN** il corpo di un `while` contiene `i := i + 1` seguito da `invariant i > 0`
- **THEN** la compilazione fallisce con `'invariant' must be at the start of a loop body or in a class body`

#### Scenario: nel corpo di una func
- **WHEN** una func ha `invariant x > 0` come prima istruzione del corpo
- **THEN** la compilazione fallisce con lo stesso errore

### Requirement: Quando si controlla un invariante di ciclo
L'invariante SHALL essere valutato ogni volta che si valuta la condizione del ciclo, subito prima:
per `while` prima della condizione, per `for` prima del confronto con il limite, per `for each`
prima di passare all'elemento seguente, per `repeat` prima di `until`. Quindi vale all'ingresso (per
`repeat` dopo il primo giro), dopo ogni giro e all'uscita.

#### Scenario: un ciclo corretto
- **WHEN** il programma esegue `var int s := 0`, `for int i := 1 to 4` con in testa `invariant s = (i - 1) * i div 2` e nel corpo `s := s + i`, poi `? s`
- **THEN** stampa `10`, senza errori (l'invariante si valuta 5 volte, l'ultima con `i = 5`)

### Requirement: Gli errori di un invariante di ciclo
Un invariante falso SHALL essere l'errore a runtime `invariant failed`, o `invariant: <msg>`, sulla
riga dell'invariante; una condizione che non e' un bool SHALL essere `invariant: the condition is not
a bool: <valore>`.

#### Scenario: un giro che rompe l'invariante
- **WHEN** un `while i < 5` ha in testa `invariant i <= 3 : "troppo"` e il corpo incrementa `i` da 0
- **THEN** il programma si ferma con `invariant: troppo` sulla riga dell'invariante, quando `i` vale 4

#### Scenario: falso all'ingresso
- **WHEN** un `while` ha `invariant x > 0` e prima del ciclo `x` vale 0
- **THEN** il programma si ferma con `invariant failed` prima di eseguire il corpo

### Requirement: Cosa vede un invariante di ciclo
L'invariante SHALL vedere i nomi visibili alla testa del ciclo, la variabile dichiarata nella testa
di un `for`/`for each` compresa, e non le variabili dichiarate nel corpo. In un `for each` alla
prima valutazione la variabile del ciclo SHALL non avere ancora un elemento (vale `nil` se e'
dichiarata nella testa).

#### Scenario: la variabile del for
- **WHEN** un `for int i := 1 to 3` ha `invariant i >= 1`
- **THEN** il ciclo gira senza errori

### Requirement: Gli invarianti di un for each chiuso con until

Gli invarianti di un `for each` SHALL essere valutati anche quando il ciclo finisce per `until`, dopo la condizione, una volta sola per giro.

#### Scenario: invariante falso all'ultimo giro
- **WHEN** un `for each int v in [1,2] until v = 1` ha `invariant s = 0` e il corpo esegue `s := 1`
- **THEN** il programma si interrompe con `invariant failed`
