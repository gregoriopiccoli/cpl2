## MODIFIED Requirements

### Requirement: Che cosa si traduce
SHALL essere traducibile un corpo che usa solo: valori e variabili locali di tipo `int`, `float`, `bool` e `str`,
con o senza `!`, e i loro array e dizionari; operatori, `iif`, `if`, `switch`, `while`, `repeat`, `for`, `begin`, `all`
ed `exists`; `raise`, `assert`, `assume`, invarianti di ciclo e contratti; func e proc `native` del modulo; costanti del
modulo con il valore scritto direttamente; i metodi di `str`, `At`, `RAt`, `Asc`, `Chr` e il modulo `math`.

#### Scenario: gli esempi
- **WHEN** si esegue `compiler --native` su `numeri.cpl`
- **THEN** esce con 0 e traduce le sei func

#### Scenario: Pow fra interi
- **WHEN** un corpo contiene `math.Pow(2, n)` con `n` di tipo `int!`
- **THEN** l'errore è `cannot translate: math.Pow of two ints: the result is an int or a float`

## ADDED Requirements

### Requirement: Operazioni sui contenitori
In un corpo `native auto` SHALL essere traducibili: letterali e costruttori con tipo di array e dict, anche annidati;
lettura e scrittura con uno o più indici; `for each` e comprensioni su una collezione; `Len`, `Append`, `Insert`,
`Remove`, `Has`, `Get`, `Keys`, `Clear` e `Clone`.

#### Scenario: gli esempi con i contenitori
- **WHEN** si esegue `compiler --native contenitori.cpl`, si compila `contenitori_native.cpp` in `contenitori.so` e si esegue `uso.cpl`
- **THEN** l'uscita è uguale a `uso.out`, come senza la libreria

### Requirement: Contenitori non traducibili
Un contenitore con elementi di altro tipo, `Values`, un `is` su un contenitore, un `raise` di un contenitore e un
`const` locale che è un contenitore SHALL NOT essere traducibili.

#### Scenario: array[any]
- **WHEN** un corpo `native auto` dichiara `var array[any] w := []` e si usa `--native`
- **THEN** l'errore è `native 'a': cannot translate: the type of 'w' must be int, float, bool, str, or an array or dict of them`

#### Scenario: Values
- **WHEN** un corpo `native auto` chiama `d.Values()` e si usa `--native`
- **THEN** l'errore è `native 'b': cannot translate: '.Values': its result is an array[any]`

### Requirement: Contenitori ricevuti
Un corpo tradotto SHALL modificare l'array o il dict di chi chiama, non una copia. Le modifiche fatte prima di un
errore SHALL restare. Una scrittura in un contenitore costante SHALL dare l'errore di cpl2.

#### Scenario: modifica sul posto
- **WHEN** `a` e `stesso` sono lo stesso array `[5,3,9,1,7]` e si chiama `contenitori.ordina(a, 0, 4)` con la libreria
- **THEN** `a` e `stesso` stampano `[1,3,5,7,9]`

#### Scenario: un errore a metà
- **WHEN** `contenitori.azzera(a, 9)` riceve un array di 5 elementi
- **THEN** l'errore è `array: index 5 out of range`, alla riga dell'assegnazione, e `a` vale `[0,0,0,0,0]`

#### Scenario: un array costante
- **WHEN** si chiama `contenitori.ordina(FISSO, 0, 1)` con `const array[int] FISSO := [2, 1]`
- **THEN** l'errore è `array: the value is constant and cannot be modified`

### Requirement: Contenitori condivisi
Due riferimenti allo stesso contenitore SHALL restare lo stesso contenitore in un corpo tradotto: fra parametri,
variabili locali, elementi di altri contenitori e risultato.

#### Scenario: due righe uguali
- **WHEN** un corpo `native auto` riceve `m`, costruita con `var array[int] r := [0, 0]` e `m := [r, r]`, ed esegue `m[0, 1] := 5`
- **THEN** con e senza la libreria `m` stampa `[[0,5],[0,5]]`

#### Scenario: il risultato è il parametro
- **WHEN** `func array[int] g(array[int] a) native auto` ha il corpo `result := a`, si esegue `var array[int] b := g(a)` e poi `b.Append(1)`
- **THEN** con e senza la libreria anche `a` ha l'elemento in più

### Requirement: Tipo degli elementi di un contenitore
Un corpo tradotto SHALL rispettare il tipo con cui il contenitore è stato creato, anche se la variabile ne dichiara
uno più ampio.

#### Scenario: nil in un array[int!]
- **WHEN** un corpo `native auto` con il parametro `array[int] a` esegue `a[0] := nil` e riceve un `array[int!]`
- **THEN** l'errore è `array[int!]: value nil is not compatible with type int!`

### Requirement: Costo di un array ricevuto
Una chiamata a una func tradotta SHALL NOT copiare per intero un array di cui il corpo usa pochi elementi.

#### Scenario: ricerca binaria
- **WHEN** si chiama 1000 volte `contenitori.cerca` su un array di un milione di elementi con la libreria
- **THEN** il tempo è dello stesso ordine di quello in cpl2 (pochi millisecondi), non di secondi

### Requirement: Ordine dei dizionari
`for each` su un dizionario e la sua stampa SHALL avere lo stesso ordine con e senza la libreria.

#### Scenario: una chiave tolta
- **WHEN** un corpo `native auto` crea `{"z": 1, "a": 2, "m": 3}`, toglie `"z"` e restituisce il dizionario
- **THEN** con e senza la libreria stampa `{m:3,a:2}`

### Requirement: Elementi con un predicato
Se un contenitore ricevuto ha elementi di un tipo con `with`, una scrittura di un corpo tradotto in quel contenitore, o
in una sua copia fatta con `Clone`, SHALL eseguire il predicato come in cpl2 con `-c`.

#### Scenario: un array di positivi
- **WHEN** un corpo `native auto` con il parametro `array[int] p` esegue `p[1] := -3` e riceve un `array[positivo]`, con `type int with this>0 positivo`
- **THEN** l'errore è `array[int with(...)]: value -3 is not compatible with type int with(...)`, con e senza la libreria
