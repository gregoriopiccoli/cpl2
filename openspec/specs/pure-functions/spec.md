# pure-functions Specification

## Purpose

Le funzioni pure: func, proc e metodi dichiarati `pure`, il cui risultato dipende solo dai
parametri (e, per un metodo, dall'istanza letta) e che non scrivono stato esterno. Il compilatore
controlla il corpo; le chiamate fatte in un contesto puro (il corpo di una funzione pura, i
contratti, `assert`/`assume`, le condizioni degli stati) controllano a runtime che il chiamato sia
puro.

## Requirements

### Requirement: Il modificatore pure

`pure` SHALL essere ammesso dopo i parametri di una func o di una proc (anche metodo), nella
posizione di `local`, da solo o insieme a `local` in qualunque ordine, ciascuno al più una volta;
ripetuto SHALL essere l'errore di compilazione contato `'pure' is repeated`. `pure` SHALL essere
una parola riservata. Il p-code di un sorgente che non usa `pure` né contratti, `assert`, `assume`
o stati con chiamate SHALL restare identico.

#### Scenario: func pura
- **WHEN** si esegue `func int quadrato(int n) pure`, `result := n * n`, `end`, `? quadrato(4)`
- **THEN** l'output è `16`

#### Scenario: pure e local
- **WHEN** si compilano al livello di modulo `func int f(int n) pure local` e `func int g(int n) local pure`
- **THEN** la compilazione riesce e `f` e `g` sono pure e local

#### Scenario: pure come nome
- **WHEN** si compila `var int pure := 1`
- **THEN** è un errore di sintassi

### Requirement: Una funzione pura non ha referenze

Un parametro per referenza (`T@ x`) di una funzione pura SHALL essere l'errore di compilazione
contato `a pure func cannot have reference parameters` (`a pure proc ...` per una proc). Un
argomento `@v` in una chiamata scritta nel corpo di una funzione pura SHALL essere l'errore
contato `'@v' cannot be passed in a pure func`.

#### Scenario: parametro per referenza
- **WHEN** si compila `proc p(int@ x) pure`, `end`
- **THEN** il compilatore esce con codice 1 e riporta `a pure proc cannot have reference parameters`

### Requirement: Una funzione pura legge solo i suoi nomi e le costanti

Nel corpo di una funzione pura (contratti compresi) un nome nudo letto SHALL essere un parametro,
una variabile del corpo (anche di blocco, di una testa di ciclo, `old.x`, `result`), un nome che il
modulo dichiara costante (func, proc, class, enum, type, const, simbolo di `import`) o un nome che
il modulo non dichiara (un built-in). Una variabile di modulo SHALL essere l'errore di
compilazione contato `'x' is a module variable: a pure func cannot read it`.

#### Scenario: costante e funzione del modulo
- **WHEN** si esegue `const int K := 3`, `func int f(int n) pure`, `result := doppio(n) + K`, `end`, `func int doppio(int n) pure`, `result := 2 * n`, `end`, `? f(1)`
- **THEN** l'output è `5`

#### Scenario: variabile di modulo
- **WHEN** si compila `var int k := 3`, `func int f(int n) pure`, `result := n + k`, `end`
- **THEN** il compilatore esce con codice 1 e riporta alla riga 3 `'k' is a module variable: a pure func cannot read it`

### Requirement: I nomi presi con from si controllano a runtime

Un nome preso con `from` è una copia, costante solo se lo era nel modulo d'origine, che il
compilatore non vede. Prima di leggerlo in una funzione pura (e prima di leggere un nome che il
modulo non ha ancora dichiarato) il compilatore SHALL emettere `PURE_READ <nome>`; a runtime, se
il modulo del codice ha quel nome e lo slot non è costante, l'esecuzione SHALL fermarsi con
`'x' is a module variable: a pure func cannot read it` alla riga della lettura.

#### Scenario: costante, func e classe prese con from
- **WHEN** il modulo `q` dichiara `const int k := 3`, `func int f(int a) pure` e `class P`, e il programma esegue `from q import k, f, P`, una func pura con `result := k + f(1)` e una con `result := P() <> nil`
- **THEN** le due func restituiscono `5` e `true`

#### Scenario: variabile presa con from
- **WHEN** il modulo `q` dichiara `var int x := 5` e il programma esegue `from q import x`, `func int g() pure`, `result := x`, `end`, `? g()`
- **THEN** l'esecuzione si ferma con `'x' is a module variable: a pure func cannot read it` alla riga di `result := x`

### Requirement: PURE_READ di un nome che il modulo non ha
`PURE_READ` di un nome che il modulo del codice non ha (un built-in) SHALL passare senza errori. Un
`.pcd` compilato prima non contiene `PURE_READ` e SHALL girare come prima.

#### Scenario: un built-in in una func pura
- **WHEN** il programma esegue `func int g(str s) pure`, `result := At("a", s)`, `end`, `? g("casa")`
- **THEN** stampa `1`

### Requirement: I nomi dichiarati dopo si controllano a fine sorgente

Un nome letto in una funzione pura e dichiarato dal modulo solo più avanti SHALL essere
controllato alla fine del sorgente con la regola delle letture, riportato alla riga dell'uso.
`thismodule` (e `this` fuori dalle classi) in una funzione pura SHALL essere l'errore contato
`thismodule cannot be used in a pure func`.

#### Scenario: funzione dichiarata dopo
- **WHEN** si esegue `func int f(int n) pure`, `result := g(n)`, `end`, `func int g(int n) pure`, `result := n + 1`, `end`, `? f(1)`
- **THEN** l'output è `2`

#### Scenario: variabile dichiarata dopo
- **WHEN** si compila `func int f(int n) pure`, `result := n + k`, `end`, `var int k := 3`
- **THEN** il compilatore esce con codice 1 e riporta alla riga 2 lo stesso errore

#### Scenario: variabili locali e cicli
- **WHEN** si esegue una func pura che dichiara `var int s := 0`, somma con `for int i := 1 to n` e assegna `result := s`, chiamata con `n = 4`
- **THEN** il risultato è `10`

### Requirement: Una funzione pura scrive solo i suoi nomi

Nel corpo di una funzione pura un'assegnazione (anche di un `for` o `for each` senza tipo) a un
nome nudo che non è un parametro né una variabile del corpo SHALL essere l'errore di
compilazione contato `'x' cannot be assigned in a pure func`. La stampa `?` SHALL essere l'errore
contato `'?' cannot be used in a pure func`.

#### Scenario: scrittura di una variabile di modulo
- **WHEN** si compila `var int k := 0`, `proc p() pure`, `k := 1`, `end`
- **THEN** il compilatore esce con codice 1 e riporta alla riga 3 `'k' cannot be assigned in a pure func`

#### Scenario: stampa
- **WHEN** si compila `proc p(int n) pure`, `? n`, `end`
- **THEN** il compilatore esce con codice 1 e riporta alla riga 2 `'?' cannot be used in a pure func`

### Requirement: Un metodo puro legge l'istanza

In un metodo `pure` l'istanza SHALL valere come un parametro in sola lettura: i campi (anche
ereditati) e `this.x` si leggono, i metodi si chiamano (con il controllo di purezza a runtime),
ma un'assegnazione a un campo, nudo o con `this.x :=`, SHALL essere l'errore di compilazione
contato `'x' cannot be assigned in a pure func`.

#### Scenario: metodo che legge un campo
- **WHEN** si esegue una classe con `var int n` e `func bool vuota() pure`, `result := n = 0`, `end`, e `? C().vuota()` dopo che `Init` ha posto `n := 0`
- **THEN** l'output è `true`

#### Scenario: metodo che scrive un campo
- **WHEN** si compila un metodo `proc azzera() pure` che contiene `n := 0`, con `n` campo della classe
- **THEN** il compilatore esce con codice 1 e riporta `'n' cannot be assigned in a pure func`

#### Scenario: campo ereditato
- **WHEN** la classe `A` dichiara `var int m := 3` e `class B(A)` ha `func int g() pure`, `result := m`, `end`, e il programma esegue `? B().g()`
- **THEN** l'output è `3`

### Requirement: Un campo ereditato omonimo di una variabile del modulo (limite noto)
Il compilatore non vede i campi ereditati, quindi in un metodo `pure` un campo ereditato con lo
stesso nome di una variabile del modulo SHALL essere trattato come la variabile del modulo, e la sua
lettura SHALL essere l'errore `'x' is a module variable: a pure func cannot read it`.

#### Scenario: campo ereditato omonimo di una variabile del modulo (limite noto)
- **WHEN** lo stesso programma dichiara anche `var int m := 0` al livello di modulo, prima delle classi
- **THEN** il compilatore esce con codice 1 e riporta alla riga di `result := m` `'m' is a module variable: a pure func cannot read it`

### Requirement: Le chiamate in un contesto puro controllano il chiamato

Ogni chiamata scritta nel corpo di una funzione pura SHALL controllare a runtime, prima di
eseguire il chiamato e prima di legare gli argomenti, che il chiamato sia puro; se non lo è SHALL
essere l'errore a runtime `<nome> is not pure`, alla riga della chiamata. Le chiamate fuori da un
contesto puro SHALL restare quelle di prima, senza controllo.

#### Scenario: parametro di tipo funzione
- **WHEN** si esegue `func int applica((int: int) f, int x) pure`, `result := f(x)`, `end`, con `doppio` pura e `incr` non pura, `? applica(doppio, 2)`, poi `applica(incr, 2)` in un `try`
- **THEN** il primo stampa `4` e il secondo dà l'errore `incr is not pure` alla riga di `f(x)`

#### Scenario: funzione non pura nel corpo
- **WHEN** una func pura chiama `g(1)`, con `g` func senza `pure`
- **THEN** la compilazione riesce e la chiamata dà a runtime `g is not pure`

#### Scenario: built-in con effetti
- **WHEN** una func pura chiama `typecheck(true)`
- **THEN** a runtime è l'errore `typecheck is not pure`

#### Scenario: built-in puro
- **WHEN** una func pura chiama `s.Upper()` e `At("a", s)`
- **THEN** le chiamate riescono

### Requirement: Che cosa è puro

Per il controllo a runtime SHALL essere puri: una func, proc o metodo dichiarati `pure` (anche
presi come valore, legati a un'istanza, raggiunti con `inherited`, o istanze di un generico
dichiarato `pure`), un built-in puro, un costruttore di contenitore tipizzato, una classe senza
inizializzatori di attributi che non ha `Init` o il cui `Init` è puro. Una classe con
inizializzatori di attributi non è mai pura, nemmeno con un `Init` puro. Nient'altro è puro.

#### Scenario: metodo legato e costruttore
- **WHEN** una func pura chiama `c.v()`, con `v` metodo `pure`, e `C()`, con `C` senza `Init` né inizializzatori
- **THEN** le chiamate riescono

#### Scenario: classe con Init non puro
- **WHEN** un `assert` chiama `D()`, con `D` che ha un `Init` senza `pure`
- **THEN** è l'errore a runtime `D is not pure`

#### Scenario: classe con inizializzatori e Init puro
- **WHEN** un `assert` chiama `J()`, con `J` che dichiara `var int x := 1` e `proc Init() pure`
- **THEN** è l'errore a runtime `J is not pure`, mentre `J2()`, con solo `proc Init() pure`, riesce

### Requirement: Built-in puri

I built-in SHALL essere puri, tranne `typecheck`, le funzioni dei moduli nativi `time`, `file`, `socket` e `ipc`,
i costruttori `file.File()` e `socket.Socket()`, i metodi di `File` e `Socket` e `StoreAttr` delle istanze. I metodi che modificano un contenitore
(`Append`, `Insert`, `Remove`, `Clear`) SHALL restare puri: la modifica degli oggetti non è
controllata in questa versione.

#### Scenario: tempo
- **WHEN** un `assert` chiama `time.Milliseconds()`
- **THEN** a runtime è l'errore `Milliseconds is not pure`

#### Scenario: attributi per nome
- **WHEN** una func `pure` con un parametro `C! c` chiama `c.LoadAttr("x")` e poi `c.StoreAttr("x", 1)`
- **THEN** la prima chiamata riesce e la seconda è l'errore `StoreAttr is not pure`

### Requirement: Le ridefinizioni restano pure

A `ENDCLASS`, un metodo che ridefinisce un metodo ereditato dichiarato `pure` senza essere `pure`
SHALL essere l'errore `class <m>.<C>: <f> redefines a pure method and must be pure`. Una
ridefinizione `pure` di un metodo non `pure` SHALL essere ammessa.

#### Scenario: ridefinizione non pura
- **WHEN** si esegue il modulo `m` con `class A` che ha `func int v() pure` e `class B(A)` che lo ridefinisce senza `pure`
- **THEN** la definizione di `B` fallisce con `class m.B: v redefines a pure method and must be pure`

### Requirement: Nessun costo per le funzioni normali

Le chiamate senza il flag di purezza SHALL eseguire lo stesso codice di prima del cambio; il costo
misurato con callgrind su `fib(22)` e su un ciclo di chiamate di metodi SHALL restare lo stesso a
meno del rumore di avvio.

#### Scenario: fib
- **WHEN** si misura `fib(22)` con callgrind prima e dopo il cambio
- **THEN** il numero di istruzioni per chiamata è lo stesso

### Requirement: Una costante letta da una funzione pura e' stabile
Poiche' `const` congela il valore, una funzione `pure` che legge una costante di modulo SHALL vedere
lo stesso contenuto a ogni chiamata: due chiamate con gli stessi argomenti danno lo stesso risultato
anche quando la costante e' un array, un dict o un'istanza.

#### Scenario: tabella costante
- **WHEN** il modulo dichiara `const array[int] tabella := [10, 20]` e `func int voce(int i) pure` con `result := tabella[i]`, e il programma esegue `? voce(1)`, poi `tabella[1] := 99` dentro un `try`, poi `? voce(1)`
- **THEN** stampa `20`, l'errore `array: the value is constant and cannot be modified`, e di nuovo `20`

### Requirement: Le funzioni di un modulo nativo sono pure se il modulo lo dichiara
Le funzioni dei moduli nativi `time` e `file`, e i metodi di `File`, SHALL restare non puri (hanno
effetti); quelle del modulo nativo `math` SHALL essere pure, tranne `Rand` e `Randomize`.

#### Scenario: time in una func pura
- **WHEN** una func pura chiama `time.Milliseconds()`
- **THEN** a runtime è l'errore `Milliseconds is not pure`

#### Scenario: math in una func pura
- **WHEN** una func pura chiama `math.Sqrt(2.0)`
- **THEN** la chiamata riesce

#### Scenario: Rand in una func pura
- **WHEN** una func pura chiama `math.Rand(3)`
- **THEN** a runtime è l'errore `Rand is not pure`

### Requirement: Chiamare un'istanza in un contesto puro

In un contesto puro la chiamata di un'istanza SHALL essere accettata solo se il `Call` della sua classe e' puro; altrimenti SHALL essere l'errore `<nome> is not pure`.

#### Scenario: Call non puro
- **WHEN** un `assert` chiama un'istanza il cui `Call` non e' `pure`
- **THEN** il programma si ferma con un errore che finisce con `is not pure`

### Requirement: Il modulo socket non e' puro

Le funzioni del modulo `socket` e i metodi di `Socket` SHALL non essere puri.

#### Scenario: in una func pura
- **WHEN** una func `pure` chiama `socket.GetHost()`
- **THEN** l'errore a runtime e' `GetHost is not pure`

### Requirement: Il modulo zip non e' puro

Le funzioni del modulo `zip` e i metodi di `Zip` SHALL non essere puri.

#### Scenario: in una func pura
- **WHEN** una func `pure` chiama `zip.Crc32("a.txt")`
- **THEN** l'errore a runtime e' `Crc32 is not pure`

### Requirement: Il modulo os e i Pipe non sono puri

Le funzioni del modulo `os` e i metodi di `file.Pipe` SHALL non essere puri.

#### Scenario: in una func pura
- **WHEN** una func `pure` chiama `os.Exist("a.txt")`
- **THEN** l'errore a runtime e' `Exist is not pure`

### Requirement: Un evento non e' puro

Emettere un evento in un contesto puro SHALL essere l'errore delle altre funzioni non pure.

#### Scenario: in una func pura
- **WHEN** una func `pure` chiama l'evento `cambiato`
- **THEN** l'errore a runtime e' `cambiato is not pure`

### Requirement: Del modulo term sono pure solo TextWidth e Fit

`term.TextWidth` e `term.Fit` SHALL essere pure. Le altre funzioni del modulo `term` SHALL non esserlo.

#### Scenario: calcolare una riga
- **WHEN** una func `pure` chiama `term.Fit("a", 3)`
- **THEN** da' il risultato senza errori

#### Scenario: leggere un tasto
- **WHEN** una func `pure` chiama `term.Key()`
- **THEN** l'errore a runtime e' `Key is not pure`
