# Spec Delta

## MODIFIED Requirements

### Requirement: STORE_LOCAL ha lo stesso effetto di STORE
`STORE_LOCAL <nome> <pos>` SHALL assegnare il valore in cima alla pila, lasciandolo sulla pila,
con lo stesso effetto di `STORE <nome>`: promozione int -> float secondo il tipo dichiarato,
check di tipo con `--typecheck`, ricerca per nome quando la posizione non corrisponde.

#### Scenario: promozione e check invariati
- **WHEN** in una proc `var float f := 0.5` e poi `f := 1`, con e senza `--typecheck`
- **THEN** `f` vale `1.0`

#### Scenario: assegnamento rifiutato
- **WHEN** con `--typecheck` in una proc `var int i := 0` e poi `i := "a"`
- **THEN** l'esecuzione fallisce con `i: value a is not compatible with type int`, come con `STORE`

### Requirement: LOAD_MODULE e STORE_MODULE hanno lo stesso risultato di LOAD e STORE
`LOAD_MODULE <nome> <pos>` SHALL dare sempre il risultato di `LOAD <nome>` nello stesso stato e
`STORE_MODULE <nome> <pos>` l'effetto di `STORE <nome>` (promozione int -> float, check di tipo,
valore lasciato sulla pila), anche quando il nome e' diventato locale nel frame, quando il
frame e' di un metodo o quando la posizione non corrisponde.

#### Scenario: fib invariato
- **WHEN** si esegue `fib(20)` compilata con `LOAD_MODULE fib 0`
- **THEN** stampa `10946`

#### Scenario: nome reso locale piu' avanti nel corpo
- **WHEN** il modulo dichiara `var int x := 7` e una proc esegue in un ciclo `? x` seguito da `var int x := 1` dentro un ramo eseguito solo al secondo giro
- **THEN** le letture stampano quello che stampano con `LOAD x`: `7` finche' il `var` non e' eseguito, poi il valore locale

#### Scenario: assegnamento con promozione
- **WHEN** il modulo dichiara `var float f := 0.5` e una proc assegna `f := 2`
- **THEN** `f` vale `2.0`

#### Scenario: assegnamento rifiutato
- **WHEN** con `--typecheck` il modulo dichiara `var int g := 0` e una proc assegna `g := "a"`
- **THEN** l'esecuzione fallisce con `g: value a is not compatible with type int`, come con `STORE`
