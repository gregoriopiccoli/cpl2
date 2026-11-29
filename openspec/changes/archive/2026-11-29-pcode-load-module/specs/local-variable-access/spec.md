# Spec Delta

## MODIFIED Requirements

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

## ADDED Requirements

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
- **WHEN** il modulo dichiara `var int x := 7` e una proc esegue in un ciclo `? x` seguito da `var int x := 1` dentro un ramo eseguito solo al secondo giro
- **THEN** le letture stampano quello che stampano con `LOAD x`: `7` finche' il `var` non e' eseguito, poi il valore locale

#### Scenario: assegnamento con promozione
- **WHEN** il modulo dichiara `var float f := 0.5` e una proc assegna `f := 2`
- **THEN** `f` vale `2.0`

#### Scenario: assegnamento rifiutato
- **WHEN** con `--typecheck` il modulo dichiara `var int g := 0` e una proc assegna `g := "a"`
- **THEN** l'esecuzione fallisce con `g: il valore a non e' compatibile con il tipo int`, come con `STORE`

### Requirement: asm mostra LOAD_MODULE e STORE_MODULE
`./asm` SHALL mostrare i due pcode con il loro nome e l'operando `<nome> <pos>` e la conversione
inversa SHALL restare byte per byte identica.

#### Scenario: listing di fib
- **WHEN** si esegue `./asm fib.pcd` dopo aver ricompilato `fib.cpl`
- **THEN** nel corpo compaiono `LOAD_MODULE fib 0` e `LOAD_LOCAL n 0`
