# local-variable-access Specification

## Purpose

Definisce come i nomi locali di func, proc e metodi vengono letti e assegnati per posizione
(`LOAD_LOCAL`/`STORE_LOCAL`), quando il compilatore li emette e la garanzia che il risultato
sia sempre identico all'accesso per nome (`LOAD`/`STORE`).

## Requirements

### Requirement: Il compilatore emette LOAD_LOCAL per i locali gia' dichiarati
Dentro il corpo di una func, proc o metodo, la lettura di un nome nudo SHALL compilarsi in
`LOAD_LOCAL <nome> <pos>` se il nome e' un parametro di quel corpo o vi e' stato dichiarato
prima dell'uso. Al livello del modulo (fuori da func, proc e classi) la lettura di un nome gia'
dichiarato nel modulo SHALL compilarsi in `LOAD_LOCAL <nome> <pos>` con la posizione del
modulo. Negli altri casi SHALL restare `LOAD <nome>`, salvo `LOAD_MODULE` (requisito a parte).

#### Scenario: parametro letto
- **WHEN** si compila `func int f(int a, int b)` con corpo `result:=b`
- **THEN** la lettura di `b` e' `LOAD_LOCAL b 1`

#### Scenario: variabile locale dopo i parametri
- **WHEN** in `proc p(int a)` si dichiara `var int c := 1` e poi si legge `c`
- **THEN** la lettura e' `LOAD_LOCAL c 1`

#### Scenario: nome del modulo
- **WHEN** dentro un metodo si legge un nome dichiarato solo nel modulo
- **THEN** la lettura resta `LOAD <nome>` (in una func o proc del modulo diventa `LOAD_MODULE`, requisito a parte)

#### Scenario: uso prima della dichiarazione
- **WHEN** nel corpo `? x` precede `var int x := 1` e il modulo non dichiara `x` prima della funzione
- **THEN** la lettura di `x` resta `LOAD x`

#### Scenario: fuori da func e proc
- **WHEN** un modulo dichiara `func int fib(int n)` e poi, al livello del modulo, esegue `? fib(32)`; e, a parte, si compila una lettura nel corpo di una classe fuori dai metodi
- **THEN** al livello del modulo la lettura di `fib` e' `LOAD_LOCAL fib 0`; nel corpo della classe resta `LOAD <nome>`

### Requirement: Il compilatore emette STORE_LOCAL per gli assegnamenti ai locali
Un assegnamento `nome := expr` dentro il corpo di una func, proc o metodo, o al livello del
modulo, SHALL compilarsi in `STORE_LOCAL <nome> <pos>` alle stesse condizioni di
`LOAD_LOCAL`; altrimenti SHALL restare `STORE <nome>`, salvo `STORE_MODULE`.
`result := expr` resta `STORE_RESULT`.

#### Scenario: assegnamento a un locale
- **WHEN** in `proc p()` si dichiara `var int i := 0` e poi si scrive `i := i+1`
- **THEN** si ottiene `LOAD_LOCAL i 0`, `INT_CONST 1`, `PLUS`, `STORE_LOCAL i 0`

#### Scenario: assegnamento a un nome esterno
- **WHEN** un metodo assegna un campo della sua istanza scrivendone il nome nudo
- **THEN** l'assegnamento resta `STORE <nome>`

#### Scenario: assegnamento al livello del modulo
- **WHEN** un modulo dichiara `var int i := 0` e poi `var int tot := 0`, e al livello del modulo scrive `tot := tot+i`
- **THEN** si ottiene `LOAD_LOCAL tot 1`, `LOAD_LOCAL i 0`, `PLUS`, `STORE_LOCAL tot 1`

### Requirement: Le posizioni contano tutte le dichiarazioni del corpo
Le posizioni SHALL contare, nell'ordine del testo, ogni nome che il corpo aggiunge al proprio
frame: i parametri, i `var` (con o senza inizializzazione, anche piu' nomi nello stesso
`var`) e i nomi nascosti che il compilatore dichiara nel corpo (variabili di blocco e della testa
dei cicli `x.<n>`, variabile del `catch`, salvataggi `old.x`). Un nome gia' dichiarato nel corpo
NON SHALL ricevere una seconda posizione. Ogni corpo
di func, proc o metodo ha le proprie posizioni, a partire da 0.

#### Scenario: piu' nomi nello stesso var
- **WHEN** `proc p(int a)` contiene `var int c := 1, x := c` e poi `var int k := 2`
- **THEN** `c`, `x` e `k` hanno posizioni 1, 2 e 3, e l'inizializzatore di `x` legge `LOAD_LOCAL c 1`

#### Scenario: variabile di blocco
- **WHEN** `proc p(int a)` contiene `var int c := 1`, poi un `if true` con `var int d := 2` e `? d`, poi `var int e := 3` e `? e`
- **THEN** le letture sono `LOAD_LOCAL d.1 2` e `LOAD_LOCAL e 3`: il nome nascosto della variabile di blocco ha la sua posizione

#### Scenario: metodi della stessa classe
- **WHEN** una classe ha `proc set(int v)` con `var int z` e `func int get()` con `var int w`
- **THEN** `v` e `w` hanno entrambi posizione 0 e `z` posizione 1, ciascuno nel proprio corpo

#### Scenario: variabile di un for
- **WHEN** in una proc `var int i` precede `for i := 1 to 3`
- **THEN** il test del ciclo legge `i` con `LOAD_LOCAL`, mentre `FOR_TO`/`FOR_NEXT` restano per nome

### Requirement: LOAD_LOCAL ha lo stesso risultato di LOAD
`LOAD_LOCAL <nome> <pos>` SHALL mettere in cima alla pila il valore che `LOAD <nome>` avrebbe
messo nello stesso stato. Se nel contesto corrente la posizione `pos` esiste e contiene
`<nome>` il valore SHALL essere letto da li'; altrimenti SHALL essere cercato per nome come fa
`LOAD`, con gli stessi errori.

#### Scenario: posizione corretta
- **WHEN** `fib(20)` e' compilata con `LOAD_LOCAL n 0` ed eseguita
- **THEN** stampa lo stesso risultato di oggi (`10946`)

#### Scenario: posizione che non corrisponde
- **WHEN** un `var` dentro un ramo `if` non eseguito sposta le posizioni dei nomi dichiarati dopo, e uno di questi viene letto
- **THEN** il valore letto e' quello corretto del nome (ricerca per nome)

#### Scenario: nome non ancora dichiarato a runtime
- **WHEN** `LOAD_LOCAL x 3` viene eseguito in un frame che ha meno di 4 nomi
- **THEN** il risultato e' quello di `LOAD x`, compreso l'errore `x name not found` se il nome non esiste da nessuna parte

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

### Requirement: asm mostra e riconverte i nuovi pcode
`./cpl2-asm` SHALL mostrare i due pcode con il loro nome e l'operando `<nome> <pos>` (es.
`LOAD_LOCAL n 0`) e la conversione inversa SHALL restare byte per byte identica.

#### Scenario: listing di fib
- **WHEN** si esegue `./cpl2-asm fib.pcd` dopo aver ricompilato `fib.cpl`
- **THEN** le letture di `n` compaiono come `LOAD_LOCAL n 0` e `LOAD fib` resta invariato

### Requirement: Le posizioni del modulo contano tutte le sue dichiarazioni
Le posizioni del modulo SHALL contare, nell'ordine del testo, ogni nome che il livello del
modulo aggiunge al proprio contesto: `var`, func e proc, class, il simbolo creato da ogni
`import` (l'ultimo componente del nome). Un nome gia' dichiarato NON SHALL ricevere una seconda
posizione.

#### Scenario: dichiarazioni di tipo diverso
- **WHEN** un modulo contiene nell'ordine `import qc_mod`, `var int g := 0`, `func int f()`, `class C`, `var int h := 1`
- **THEN** le posizioni sono `qc_mod` 0, `g` 1, `f` 2, `C` 3, `h` 4

### Requirement: Il compilatore emette LOAD_MODULE e STORE_MODULE nelle func e proc
Nel corpo di una func o proc dichiarata al livello del modulo (non un metodo), la lettura o
l'assegnamento di un nome nudo che non e' un locale gia' dichiarato del corpo ed e' gia'
dichiarato al livello del modulo SHALL compilarsi in `LOAD_MODULE <nome> <pos>` /
`STORE_MODULE <nome> <pos>` con la posizione del modulo.

#### Scenario: ricorsione
- **WHEN** un modulo dichiara per prima `func int fib(int n)` che chiama `fib(n-1)`
- **THEN** nel corpo la lettura di `fib` e' `LOAD_MODULE fib 0`

#### Scenario: contatore globale
- **WHEN** un modulo dichiara `var int g := 0` e poi `proc incr()` con corpo `g := g+1`
- **THEN** il corpo contiene `LOAD_MODULE g 0` e `STORE_MODULE g 0`

#### Scenario: nome dichiarato nel modulo dopo la funzione
- **WHEN** `proc a()` chiama `b()` e `proc b()` e' dichiarata piu' sotto nel modulo
- **THEN** la lettura di `b` dentro `a` resta `LOAD b`

### Requirement: LOAD_MODULE e STORE_MODULE hanno lo stesso risultato di LOAD e STORE
`LOAD_MODULE <nome> <pos>` SHALL dare sempre il risultato di `LOAD <nome>` nello stesso stato e
`STORE_MODULE <nome> <pos>` l'effetto di `STORE <nome>` (promozione int -> float, check di tipo,
valore lasciato sulla pila), anche quando il nome e' diventato locale nel frame, quando il
frame e' di un metodo o quando la posizione non corrisponde.

#### Scenario: fib invariato
- **WHEN** si esegue `fib(20)` compilata con `LOAD_MODULE fib 0`
- **THEN** stampa `10946`

#### Scenario: nome reso locale piu' avanti nel corpo
- **WHEN** il modulo dichiara `var int x := 7` e una proc esegue `? x`, poi `var int x := 1`, poi `? x`
- **THEN** la prima lettura e' `LOAD_MODULE x 0` e stampa `7`, la seconda e' `LOAD_LOCAL` e stampa `1`, come con `LOAD x`

#### Scenario: nome dichiarato in un blocco
- **WHEN** il modulo dichiara `var int x := 7` e una proc esegue in un ciclo di tre giri `? x` seguito da un ramo, eseguito solo al secondo giro, con `var int x := 1` e `? x`
- **THEN** la `x` del ramo e' una variabile di blocco (`x.1`), le letture fuori dal ramo restano quelle del modulo: stampa `7`, `7`, `1`, `7`

#### Scenario: assegnamento con promozione
- **WHEN** il modulo dichiara `var float f := 0.5` e una proc assegna `f := 2`
- **THEN** `f` vale `2.0`

#### Scenario: assegnamento rifiutato
- **WHEN** con `--typecheck` il modulo dichiara `var int g := 0` e una proc assegna `g := "a"`
- **THEN** l'esecuzione fallisce con `g: value a is not compatible with type int`, come con `STORE`

### Requirement: asm mostra LOAD_MODULE e STORE_MODULE
`./cpl2-asm` SHALL mostrare i due pcode con il loro nome e l'operando `<nome> <pos>` e la conversione
inversa SHALL restare byte per byte identica.

#### Scenario: listing di fib
- **WHEN** si esegue `./cpl2-asm fib.pcd` dopo aver ricompilato `fib.cpl`
- **THEN** nel corpo compaiono `LOAD_MODULE fib 0` e `LOAD_LOCAL n 0`
