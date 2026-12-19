## ADDED Requirements

### Requirement: Un risultato non assegnato si controlla alla fine della func
Con il check di tipo acceso, quando una func termina normalmente (in fondo al corpo, dopo i `post`)
con `result` ancora `nil`, il sistema SHALL controllare il risultato come per l'assegnazione
`result := nil`: se il tipo del risultato non accetta `nil` l'esecuzione SHALL fermarsi con l'errore
`result: value nil is not compatible with type <tipo>`, sulla riga dell'`end` della func (o dell'ultimo
`post` scritto in coda). Un tipo del risultato che accetta `nil` SHALL NOT dare errore.

#### Scenario: func int! che non assegna result
- **WHEN** il check di tipo e' acceso e `func int! f()` (corpo `? 1`, `end` alla riga 3 di `m`) viene chiamata
- **THEN** il programma stampa `1` e si ferma con `m:3: result: value nil is not compatible with type int!`

#### Scenario: assegnato su un solo ramo
- **WHEN** il check di tipo e' acceso e `func int! g(bool b)` assegna `result := 1` solo dentro `if b`
- **THEN** `g(true)` vale `1` e `g(false)` si ferma con `result: value nil is not compatible with type int!`

#### Scenario: un tipo che accetta nil
- **WHEN** il check di tipo e' acceso e `func int h()` non assegna `result`
- **THEN** `h()` vale `nil`, senza errori

#### Scenario: un metodo e una func generica
- **WHEN** il check di tipo e' acceso, un metodo `func C! m()` e un'istanziazione `id[int]` di `func [T] T! id(T x)` finiscono senza assegnare `result`
- **THEN** entrambe le chiamate si fermano con l'errore del risultato (`... with type <class m.C>!`, `... with type int!`)

### Requirement: Quando il risultato non si controlla
Una func uscita con un'eccezione SHALL NOT essere controllata alla fine. Senza il check di tipo la
fine di una func SHALL NOT controllare niente, come oggi.

#### Scenario: senza check di tipo
- **WHEN** il check di tipo e' spento e `func int! f()` non assegna `result`
- **THEN** `f()` vale `nil`, senza errori

#### Scenario: uscita per eccezione
- **WHEN** il check di tipo e' acceso e `func int! f()` esegue `raise("x")` dentro un `try` del chiamante
- **THEN** il `catch` riceve l'errore `x`, non quello del risultato

### Requirement: Il controllo del risultato non costa senza check di tipo
La fine di una func SHALL costare al massimo un test in piu' (il flag del check di tipo) quando il
check di tipo e' spento, e il controllo vero SHALL girare solo con il check acceso e `result` nil.

#### Scenario: misura
- **WHEN** si misura `fib(22)` con callgrind prima e dopo la change, senza `-c`
- **THEN** le istruzioni per chiamata crescono al massimo di un paio
