# reference-parameters Specification

## Purpose
Parametri per referenza di proc, func e metodi: `T@ x` nella dichiarazione e `@nome` alla chiamata
legano il parametro a una variabile del chiamante, che il corpo legge e scrive direttamente; non
passato, il parametro usa una variabile privata (parametro di uscita opzionale).

## Requirements

### Requirement: Un parametro per referenza legge e scrive la variabile del chiamante
Una proc, func o metodo con un parametro `T@ x` chiamato con `@nome` SHALL leggere, a ogni uso di
`x` nel corpo, il valore corrente della variabile `nome` del chiamante, e SHALL scrivere in quella
variabile, nel momento stesso, ogni assegnazione a `x`. Le altre forme di uso di `x` (argomento,
`x.metodo()`, `x[i]`, `x[i] := v`) SHALL agire sul valore della variabile.

#### Scenario: scrittura nel chiamante
- **WHEN** il programma dichiara `proc p(int@ x)` con corpo `x := x + 1` ed esegue `var int byref := 100`, `p(@byref)`, `? byref`
- **THEN** stampa `101`

#### Scenario: la scrittura si vede subito
- **WHEN** `byref` è una variabile del modulo e `proc q(int@ x)` esegue `x := 5` e poi `? byref`, chiamata con `q(@byref)`
- **THEN** stampa `5`

#### Scenario: due risultati
- **WHEN** il programma dichiara `proc divmod(int a, int b, int@ q, int@ r)` che assegna `q := a div b` e `r := a mod b`, ed esegue `divmod(17, 5, @x, @y)` con `x`, `y` interi e poi `? x, ' ', y`
- **THEN** stampa `3 2`

#### Scenario: contenitore per referenza
- **WHEN** `proc ap(array[int]@ a)` esegue `a := [9]` e chiamata su `var array[int] v := [1]` con `ap(@v)`, poi `? v`
- **THEN** stampa `[9]`

### Requirement: Variabili che si possono passare per referenza
`@nome` SHALL indicare la variabile che una lettura di `nome` troverebbe in quel punto: una
variabile locale (anche un parametro), una variabile del modulo, un campo dell'istanza in un
metodo. Se `nome` è un parametro per referenza SHALL indicare la variabile a cui è legato. Un
built-in SHALL essere un errore a runtime `@<nome>: not a variable`. Un nome assente è `name not
found` come per una lettura.

#### Scenario: referenza ripassata
- **WHEN** `proc a1(int@ x)` chiama `a2(@x)` con `proc a2(int@ y)` che assegna `y := 7`, e il programma esegue `a1(@v)` e `? v`
- **THEN** stampa `7`

#### Scenario: campo d'istanza
- **WHEN** un metodo di una classe con campo `var int n := 1` esegue `p(@n)` con `proc p(int@ x)` che incrementa `x`, e poi il programma stampa il campo
- **THEN** stampa `2`

#### Scenario: nome che non è una variabile
- **WHEN** il programma esegue `p(@At)`
- **THEN** l'esecuzione fallisce con `@At: not a variable`

### Requirement: Le costanti non si passano per referenza
Un nome dichiarato costante (classe, enum, simbolo di un `import`, modulo nativo compreso, func,
proc, `const`) SHALL essere l'errore di compilazione `'<nome>' is a constant and cannot be passed by
reference` quando il compilatore lo conosce già, altrimenti (per esempio una classe dichiarata dopo
la func che la passa) l'errore a runtime `@<nome>: a constant cannot be passed by reference`.

#### Scenario: classe, enum o modulo nativo
- **WHEN** si compila `p(@C)` con `class C` dichiarata prima, oppure `p(@alfa)` con `enum alfa a1`, oppure `p(@time)` dopo `import time`
- **THEN** il compilatore segnala `'C' is a constant and cannot be passed by reference` (`'alfa'`, `'time'`) ed esce con codice diverso da 0

#### Scenario: classe dichiarata dopo
- **WHEN** `proc g()` esegue `p(@C)`, `class C` è dichiarata dopo `g` e il programma chiama `g()`
- **THEN** l'esecuzione fallisce con `@C: a constant cannot be passed by reference`

### Requirement: Il tipo della variabile è uguale al tipo del parametro
Alla chiamata il tipo dichiarato della variabile SHALL essere uguale al tipo del parametro (ciascuno
sottotipo dell'altro), con e senza `--typecheck`; altrimenti la chiamata SHALL fallire senza
eseguire il corpo con `parameter '<x>' is <T>@, @<nome> is <U> calling <proc>`. Le scritture
attraverso la referenza SHALL seguire le regole di assegnazione della variabile (promozione int ->
float sempre, check sotto `--typecheck`).

#### Scenario: tipi diversi
- **WHEN** il programma dichiara `var float f := 1.0` e chiama `p(@f)` con `proc p(int@ x)`
- **THEN** l'esecuzione fallisce con `parameter 'x' is int@, @f is float calling p`

#### Scenario: promozione nella scrittura
- **WHEN** `proc pf(float@ x)` esegue `x := 2` ed è chiamata su `var float f := 1.0` con `pf(@f)`, poi `? f`
- **THEN** stampa `2.0`

### Requirement: Passaggio per referenza e per nome
Un parametro per referenza SHALL ricevere `@nome` sia per posizione sia per nome (`p(x:=@byref)`),
mescolato con valori normali e parametri per nome secondo le regole esistenti.

#### Scenario: per nome
- **WHEN** il programma chiama `divmod(b:=5, r:=@y, a:=17, q:=@x)` e poi `? x, ' ', y`
- **THEN** stampa `3 2`

### Requirement: Corrispondenza tra referenze e parametri
La chiamata SHALL fallire a runtime senza eseguire il corpo quando: un parametro per referenza
riceve un valore senza `@` (`parameter '<x>' is by reference: pass @name calling <proc>`); `@nome`
va a un parametro normale, anche di un built-in, o a un variadico (`parameter '<x>' is not by reference
calling <proc>`, per i valori in più di un variadico il nome è quello del variadico). Un parametro
per referenza non passato non è un errore (requisito successivo).

#### Scenario: valore senza @
- **WHEN** il programma chiama `p(byref)` con `proc p(int@ x)`
- **THEN** l'esecuzione fallisce con `parameter 'x' is by reference: pass @name calling p`

#### Scenario: @ a un parametro normale
- **WHEN** il programma chiama `n(@v)` con `proc n(int x)`
- **THEN** l'esecuzione fallisce con `parameter 'x' is not by reference calling n`

### Requirement: Un parametro per referenza non passato usa una variabile privata
Un parametro per referenza `T@ x` non passato SHALL essere legato a una variabile privata della
chiamata, di tipo `T`, che sparisce alla fine della chiamata. Il valore iniziale SHALL essere il
default `T@ x := <espressione>` (calcolato a ogni chiamata) o `nil`, con le regole di un parametro
normale non passato.

#### Scenario: risultato non richiesto
- **WHEN** il programma chiama `divmod(17, 5, @x)` con `proc divmod(int a, int b, int@ q, int@ r)` e poi `? x`
- **THEN** stampa `3` e la chiamata non fallisce

#### Scenario: solo per nome
- **WHEN** il programma chiama `divmod(17, 5, r:=@y)` e poi `? y`
- **THEN** stampa `2`

#### Scenario: default
- **WHEN** `proc conta(int@ n := 10)` esegue `n := n + 1` e `? n`, e il programma chiama `conta()` e poi `conta(@v)` con `var int v := 0`, poi `? v`
- **THEN** la prima chiamata stampa `11`, la seconda `1`, e poi stampa `1`

#### Scenario: senza default
- **WHEN** `proc pn(any@ x)` esegue `? x` ed è chiamata come `pn()`
- **THEN** stampa `nil`

### Requirement: @ solo negli argomenti di una chiamata
Il compilatore SHALL accettare `@nome` solo come argomento di una chiamata (posizionale o per nome);
in ogni altra posizione SHALL segnalare un errore di sintassi.

#### Scenario: assegnazione a @x
- **WHEN** si compila `@x := 1`
- **THEN** il compilatore segnala un errore di sintassi ed esce con codice diverso da 0

#### Scenario: @x in un'espressione
- **WHEN** si compila `var any r := @x`
- **THEN** il compilatore segnala un errore di sintassi

### Requirement: Un parametro per referenza non è variabile di un ciclo
Un `for` o un `for each` (anche nelle comprehension) la cui variabile o chiave è un parametro per
referenza SHALL fallire a runtime all'inizio del ciclo con
`<x>: a reference parameter cannot be a loop variable`.

#### Scenario: for su un parametro per referenza
- **WHEN** `proc p(int@ x)` esegue `for x:=1 to 3` ... `end`
- **THEN** l'esecuzione fallisce con `x: a reference parameter cannot be a loop variable`

### Requirement: Stampa e sottotipo della firma
La stampa di una proc, func o metodo SHALL mostrare un parametro per referenza come `T@ nome`; la
firma come tipo di un valore SHALL mostrarlo come `T@`. Nel sottotipo tra firme un parametro per
referenza SHALL corrispondere solo a un parametro per referenza di tipo uguale, e un parametro
normale solo a un parametro normale.

#### Scenario: stampa
- **WHEN** il programma dichiara nel modulo `m` `proc divmod(int a, int b, int@ q, int@ r)` ed esegue `? divmod`
- **THEN** stampa `<proc m.divmod(int a, int b, int@ q, int@ r) -- pcode>`

#### Scenario: sottotipo
- **WHEN** il programma esegue `? is(p, (int))` con `proc p(int@ x)`
- **THEN** stampa `false`

### Requirement: Nessun costo senza referenze
Le chiamate e gli accessi alle variabili che non usano parametri per referenza SHALL NOT eseguire
istruzioni in più.

#### Scenario: nessuna istruzione in più
- **WHEN** si misura con callgrind il numero di istruzioni eseguite dall'interprete su `fib(22)` e su un programma di sole chiamate di metodi con parametri posizionali, prima e dopo la modifica, con lo stesso p-code
- **THEN** il conteggio dopo la modifica non supera quello di prima

### Requirement: PARM_REF e LOADREF non sono più p-code non implementati
L'interprete SHALL riconoscere `PARM_REF` e `LOADREF`: un `.pcd` che li contiene non SHALL terminare
con `pcode not implemented`.

#### Scenario: programma con referenze
- **WHEN** si compila ed esegue un programma con `proc p(int@ x)` e `p(@v)`
- **THEN** l'esecuzione termina con exit 0
