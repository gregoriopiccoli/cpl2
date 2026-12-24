# native-translation Specification

## Purpose
Le func e proc `native auto`: il compilatore ricava dal corpo cpl2 il corpo C++ della libreria nativa. Definisce quali
corpi si traducono, le garanzie di uguaglianza con cpl2 eseguito con `--typecheck` e che cosa succede quando la libreria
non è aggiornata.

## Requirements

### Requirement: native auto
Una func o proc del modulo la cui firma finisce con `native auto` SHALL avere il corpo cpl2 sotto la firma, chiuso
da `end`; con `native auto ...` SHALL averlo in `... func <nome>` o `... proc <nome>`. Per il resto SHALL
comportarsi come con `native ...`: stessi tipi al confine, stessi controlli, corpo cpl2 se la libreria manca.
`auto` SHALL restare un nome utilizzabile.

#### Scenario: senza libreria
- **WHEN** `numeri.cpl` dichiara `fib` con `native auto` e il suo corpo, non c'è `numeri.so` e si esegue `? numeri.fib(30)`
- **THEN** stampa `832040` e niente su stderr

#### Scenario: auto come nome
- **WHEN** un sorgente contiene `var int auto := 3` e `? auto`
- **THEN** si compila e stampa `3`

### Requirement: Corpi generati
`compiler --native <x>.cpl` SHALL scrivere in `<x>_native.cpp` il corpo C++ di ogni func e proc `native auto`. Se
tutte le func e proc `native` del modulo sono `native auto`, la libreria SHALL potersi compilare dal solo
`<x>_native.cpp`.

#### Scenario: nessun file scritto a mano
- **WHEN** si esegue `compiler --native numeri.cpl`, si compila `numeri_native.cpp` in `numeri.so` e si esegue `uso.cpl`
- **THEN** l'uscita è uguale a `uso.out`

### Requirement: Stessi risultati di cpl2
Il corpo tradotto SHALL dare lo stesso valore del corpo cpl2 eseguito con `--typecheck`, compresa l'ultima cifra
dei `float`. Il file generato SHALL NOT compilarsi con opzioni che cambiano il calcolo dei `float`, come
`-ffast-math`.

#### Scenario: float
- **WHEN** una func `native auto` esegue `result := result * 0.1 + i / 3.0` in un ciclo da 19 a 1
- **THEN** con e senza libreria stampa `0.411522633744856`

### Requirement: Stessi errori di cpl2
Un errore in un corpo tradotto SHALL avere messaggio, modulo, riga e valore uguali a quelli del corpo cpl2
eseguito con `--typecheck`: trabocco, divisione per zero, `nil` in un'operazione o in un tipo con `!`, `result` non
assegnato, `assert`, contratti e `raise`. Le righe sono quelle del sorgente da cui la libreria è stata compilata.

#### Scenario: trabocco
- **WHEN** `numeri.fattoriale(25)` trabocca alla riga 45 di `numeri.cpl`
- **THEN** l'errore è `numeri:45: integer overflow`

#### Scenario: il valore di raise
- **WHEN** il corpo esegue `raise("voto negativo")` e chi chiama ha `catch (str s)`
- **THEN** il `catch` prende l'errore e `s` vale `voto negativo`

### Requirement: Contratti nelle chiamate fra func tradotte
Una chiamata da un corpo tradotto a una func o proc `native` dello stesso modulo SHALL eseguire i `pre` e i `post`
di quella chiamata, come in cpl2.

#### Scenario: pre falso nella ricorsione
- **WHEN** `func int! g(int! n) n >= 0 >> native auto` ha il corpo `result := g(n - 1)` e si chiama `g(2)`
- **THEN** l'errore è `pre: n >= 0`

### Requirement: Che cosa si traduce
SHALL essere traducibile un corpo che usa solo: valori e variabili locali di tipo `int`, `float`, `bool` e `str`,
con o senza `!`, e i loro array e dizionari; operatori, `iif`, `if`, `switch`, `while`, `repeat`, `for`, `begin`, `all`
ed `exists`; `raise`, `assert`, `assume`, invarianti di ciclo e contratti; func e proc `native` del modulo; costanti del
modulo con il valore scritto direttamente; i metodi di `str`, `At`, `RAt`, `Asc`, `Chr`, `Str` e il modulo `math`.

#### Scenario: gli esempi
- **WHEN** si esegue `compiler --native` su `numeri.cpl`
- **THEN** esce con 0 e traduce le sei func

#### Scenario: Pow fra interi
- **WHEN** un corpo contiene `math.Pow(2, n)` con `n` di tipo `int!`
- **THEN** l'errore è `cannot translate: math.Pow of two ints: the result is an int or a float`

### Requirement: Corpi non traducibili
Con `--native`, una func o proc `native auto` che non si può tradurre SHALL essere un errore contato, alla riga del
primo costrutto non ammesso, `native '<f>': cannot translate: <motivo>`; i file C++ SHALL NOT essere scritti e il
`.pcd` SHALL essere valido. Senza `--native` il compilatore SHALL NOT segnalare niente.

#### Scenario: una variabile del modulo
- **WHEN** il corpo di `a` legge `contatore`, una variabile del modulo, e si usa `--native`
- **THEN** l'errore è `native 'a': cannot translate: 'contatore' is a module variable`

#### Scenario: senza --native
- **WHEN** si compila lo stesso sorgente senza `--native`
- **THEN** il compilatore esce con 0 e la func si esegue in cpl2

### Requirement: Libreria non aggiornata
Se il corpo, i contratti, le costanti usate o le func chiamate di una func `native auto` sono cambiati dopo la
compilazione della libreria, l'interprete SHALL eseguire il corpo cpl2 e scrivere su stderr la nota
`native '<f>': the cpl2 body has changed: the cpl2 body is used`. Una modifica che sposta soltanto le righe SHALL
NOT avere questo effetto.

#### Scenario: corpo cambiato
- **WHEN** si modifica il corpo di `primi`, si ricompila solo `numeri.pcd` e si esegue `numeri.primi(100)`
- **THEN** compare la nota e il risultato è quello del corpo nuovo

### Requirement: Parametri riassegnati e post
Un `post` di una func `native auto` che legge un parametro assegnato dal corpo SHALL NOT essere traducibile.

#### Scenario: post su un parametro riassegnato
- **WHEN** il corpo di `f` esegue `n := n + 1`, finisce con `post n > 0` e si usa `--native`
- **THEN** l'errore è `native 'f': cannot translate: a post reads 'n', that the body assigns`

### Requirement: Operazioni sui contenitori
In un corpo `native auto` SHALL essere traducibili: letterali e costruttori con tipo di array e dict, anche annidati;
lettura e scrittura con uno o più indici; `for each` e comprensioni su una collezione; `Len`, `Append`, `Insert`,
`Remove`, `Has`, `Get`, `Keys`, `Clear` e `Clone`.

#### Scenario: gli esempi con i contenitori
- **WHEN** si esegue `compiler --native contenitori.cpl`, si compila `contenitori_native.cpp` in `contenitori.so` e si esegue `uso_contenitori.cpl`
- **THEN** l'uscita è uguale a `uso_contenitori.out`, come senza la libreria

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

### Requirement: Str nei corpi tradotti

In un corpo `native auto` una chiamata di `Str` SHALL essere traducibile con ogni argomento di un tipo ammesso in quei
corpi (`int`, `float`, `bool`, `str`, i loro array e dizionari) e con `nil`, e SHALL dare la stessa stringa
dell'interprete, compreso l'ordine delle voci di un dizionario.

#### Scenario: valori semplici
- **WHEN** il corpo di `func str! f(int n, float! x) native auto` e' `result := Str(n) + " " + Str(x)` e si chiama
  `f(nil, 2)` con la libreria e senza
- **THEN** il risultato e' `nil 2.0` in entrambi i casi

#### Scenario: contenitori
- **WHEN** il corpo di `func str! g(array[int]! a, dict[int]! d) native auto` e' `result := Str(a) + Str(d)` e si chiama
  `g([1, nil], {"b": 1, "a": 2, "c": 3})` con la libreria e senza
- **THEN** il risultato e' lo stesso in entrambi i casi e comincia con `[1,nil]{`
