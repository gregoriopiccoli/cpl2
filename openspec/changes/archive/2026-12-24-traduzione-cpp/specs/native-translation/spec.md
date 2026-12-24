## ADDED Requirements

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
con o senza `!`; operatori, `iif`, `if`, `switch`, `while`, `repeat`, `for`, `begin`, `all` ed `exists` su intervalli;
`raise`, `assert`, `assume`, invarianti di ciclo e contratti; func e proc `native` del modulo; costanti del modulo con
il valore scritto direttamente; i metodi di `str`, `At`, `RAt`, `Asc`, `Chr` e il modulo `math`.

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
