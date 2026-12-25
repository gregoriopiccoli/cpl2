## ADDED Requirements

### Requirement: IntVal, FloatVal e Val trasformano un testo in un numero
`IntVal(text, fallback)` SHALL dare un `int`, `FloatVal(text, fallback)` un `float`, `Val(text, fallback)` un `int` se il testo e' un intero e un `float` se ha il punto o l'esponente. Gli spazi all'inizio e alla fine SHALL essere ignorati e il separatore dei decimali e' sempre il punto.

#### Scenario: numeri
- **WHEN** si esegue `? IntVal(" 12 "), " ", FloatVal("12"), " ", Val("12"), " ", Val("-3.5"), " ", Val("1e3")`
- **THEN** stampa `12 12.0 12 -3.5 1000.0`

### Requirement: Un testo che non e' un numero da' fallback
Se `text` e' `nil`, non e' tutto un numero o il numero non e' rappresentabile, `IntVal`, `FloatVal` e `Val` SHALL dare `fallback`, che vale `nil` se non si passa, senza errori.

#### Scenario: testi sbagliati
- **WHEN** si esegue `? IntVal("abc"), " ", IntVal("12abc", 0), " ", IntVal("3.5"), " ", FloatVal("3,5"), " ", Val(nil, -1)`
- **THEN** stampa `nil 0 nil nil -1`

#### Scenario: oltre il massimo
- **WHEN** si esegue `? IntVal("9223372036854775807"), " ", IntVal("9223372036854775808")`
- **THEN** stampa `9223372036854775807 nil`

### Requirement: Max e Min fra piu' valori
`Max(values ...)` e `Min(values ...)` SHALL dare il maggiore e il minore dei valori passati, confrontati con `<`, com'erano. I `nil` si saltano; senza altri valori il risultato e' `nil`; fra valori uguali resta il primo.

#### Scenario: tipi diversi
- **WHEN** si esegue `? Max(3, 7, 5), " ", Min(2, 1.5), " ", Max("a", "c", "b"), " ", Max(nil, 4), " ", Max()`
- **THEN** stampa `7 1.5 c 4 nil`

#### Scenario: elementi di un array
- **WHEN** `a` vale `[4, 9, 2]` e si esegue `? Min(a!)`
- **THEN** stampa `2`

#### Scenario: valori non confrontabili
- **WHEN** si esegue `Max(1, "a")` in un `try`
- **THEN** e' l'errore del confronto fra un `int` e una stringa

### Requirement: Un built-in puo' avere un parametro variadico
L'ultimo parametro di un built-in SHALL poter raccogliere gli argomenti posizionali in piu', con le regole di `T nome ...` di una func, e la firma stampata SHALL mostrarlo con `...`.

#### Scenario: firma
- **WHEN** si esegue `? Max`
- **THEN** stampa `<func any builtin.Max(any values ...) -- built-in>`
