# local-variable-access Specification

## Purpose

Definisce come i nomi locali di func, proc e metodi vengono letti e assegnati per posizione
(`LOAD_LOCAL`/`STORE_LOCAL`), quando il compilatore li emette e la garanzia che il risultato
sia sempre identico all'accesso per nome (`LOAD`/`STORE`).

## Requirements

### Requirement: Il compilatore emette LOAD_LOCAL per i locali gia' dichiarati
Dentro il corpo di una func, proc o metodo, la lettura di un nome nudo SHALL compilarsi in
`LOAD_LOCAL <nome> <pos>` se il nome e' un parametro di quel corpo o vi e' stato dichiarato
prima dell'uso; altrimenti SHALL restare `LOAD <nome>`. `pos` e' l'ordine di dichiarazione
nel corpo, parametri compresi, a partire da 0.

#### Scenario: parametro letto
- **WHEN** si compila `func int f(int a, int b)` con corpo `result:=b`
- **THEN** la lettura di `b` e' `LOAD_LOCAL b 1`

#### Scenario: variabile locale dopo i parametri
- **WHEN** in `proc p(int a)` si dichiara `var int c := 1` e poi si legge `c`
- **THEN** la lettura e' `LOAD_LOCAL c 1`

#### Scenario: nome del modulo
- **WHEN** dentro una func si legge un nome dichiarato solo nel modulo (es. la func stessa, ricorsiva)
- **THEN** la lettura resta `LOAD <nome>`

#### Scenario: uso prima della dichiarazione
- **WHEN** nel corpo `? x` precede `var int x := 1`
- **THEN** la lettura di `x` resta `LOAD x`

#### Scenario: fuori da func e proc
- **WHEN** si compila una lettura al livello del modulo o nel corpo di una classe fuori dai metodi
- **THEN** resta `LOAD <nome>`

### Requirement: Il compilatore emette STORE_LOCAL per gli assegnamenti ai locali
Un assegnamento `nome := expr` dentro il corpo di una func, proc o metodo SHALL compilarsi in
`STORE_LOCAL <nome> <pos>` alle stesse condizioni di `LOAD_LOCAL`; altrimenti SHALL restare
`STORE <nome>`. `result := expr` resta `STORE_RESULT`.

#### Scenario: assegnamento a un locale
- **WHEN** in `proc p()` si dichiara `var int i := 0` e poi si scrive `i := i+1`
- **THEN** si ottiene `LOAD_LOCAL i 0`, `INT_CONST 1`, `PLUS`, `STORE_LOCAL i 0`

#### Scenario: assegnamento a un nome esterno
- **WHEN** un metodo assegna un campo della sua istanza scrivendone il nome nudo
- **THEN** l'assegnamento resta `STORE <nome>`

### Requirement: Le posizioni contano tutte le dichiarazioni del corpo
Le posizioni SHALL contare, nell'ordine del testo, ogni nome che il corpo aggiunge al proprio
frame: oggi i parametri e i `var` (con o senza inizializzazione, anche piu' nomi nello stesso
`var`). Un nome gia' dichiarato nel corpo NON SHALL ricevere una seconda posizione. Ogni corpo
di func, proc o metodo ha le proprie posizioni, a partire da 0.

#### Scenario: piu' nomi nello stesso var
- **WHEN** `proc p(int a)` contiene `var int c := 1, x := c` e poi `var int k := 2`
- **THEN** `c`, `x` e `k` hanno posizioni 1, 2 e 3, e l'inizializzatore di `x` legge `LOAD_LOCAL c 1`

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
- **THEN** l'esecuzione fallisce con `i: il valore a non e' compatibile con il tipo int`, come con `STORE`

### Requirement: asm mostra e riconverte i nuovi pcode
`./asm` SHALL mostrare i due pcode con il loro nome e l'operando `<nome> <pos>` (es.
`LOAD_LOCAL n 0`) e la conversione inversa SHALL restare byte per byte identica.

#### Scenario: listing di fib
- **WHEN** si esegue `./asm fib.pcd` dopo aver ricompilato `fib.cpl`
- **THEN** le letture di `n` compaiono come `LOAD_LOCAL n 0` e `LOAD fib` resta invariato
