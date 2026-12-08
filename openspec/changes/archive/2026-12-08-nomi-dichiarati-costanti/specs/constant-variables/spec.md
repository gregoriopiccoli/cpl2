# Spec Delta

## ADDED Requirements

### Requirement: I nomi dichiarati sono costanti
I nomi dichiarati da `func`, `proc`, `class`, `type` e `enum`, e il simbolo che `import` aggiunge
(l'ultimo componente del nome del modulo), SHALL essere costanti con le regole di `const`: il
compilatore rifiuta le assegnazioni che vede e l'interprete quelle che il compilatore non vede.

#### Scenario: assegnare una func
- **WHEN** si compila `func int f()`, `result := 1`, `end` seguito da `f := nil`
- **THEN** il compilatore segnala `'f' is a constant and cannot be assigned` e il codice d'uscita è 1

#### Scenario: assegnare un alias di tipo
- **WHEN** si compila `type int with this>0 positivo` seguito da `positivo := nil`
- **THEN** il compilatore segnala `'positivo' is a constant and cannot be assigned`

#### Scenario: assegnare il simbolo di un import
- **WHEN** si compila `import q` seguito da `q := 1`
- **THEN** il compilatore segnala `'q' is a constant and cannot be assigned`

#### Scenario: una proc come variabile di un for
- **WHEN** si compila `proc p()`, `end` seguito da `for p := 1 to 3`, `end`
- **THEN** il compilatore segnala `'p' is a constant and cannot be assigned`

#### Scenario: una classe per referenza
- **WHEN** si compila `class c`, `end`, `proc r(any@ x)`, `end` e `r(@c)`
- **THEN** il compilatore segnala `'c' is a constant and cannot be passed by reference`

#### Scenario: assegnamento qualificato da un altro modulo
- **WHEN** il modulo `m` dichiara `func int f()` e un programma esegue `import m` e `m.f := nil` in un `try`
- **THEN** il `catch` riceve `f: a constant cannot be assigned` e `m.f()` funziona ancora

#### Scenario: uso prima della dichiarazione
- **WHEN** un programma dichiara `proc p()`, `g := nil`, `end`, poi `func int g()`, `result := 1`, `end`, poi chiama `p()` in un `try`
- **THEN** il `catch` riceve `g: a constant cannot be assigned`

#### Scenario: enum
- **WHEN** un programma dichiara `enum colore rosso, verde` e un `try` esegue `thismodule.colore := nil` da una proc compilata prima dell'enum
- **THEN** il `catch` riceve `colore: a constant cannot be assigned`

#### Scenario: from copia la costanza
- **WHEN** il modulo `m` dichiara `func int f()` e un programma esegue `from m import f` e `f := nil` in un `try`
- **THEN** il programma compila, il `catch` riceve `f: a constant cannot be assigned` e `f()` funziona ancora

### Requirement: I metodi e gli enum di classe sono costanti
I membri di una classe dichiarati da `func`, `proc` ed `enum` SHALL essere costanti nella classe,
nelle sue istanze e nelle classi derivate che li ereditano. Gli attributi dichiarati con `var`
restano assegnabili.

#### Scenario: metodo assegnato su un'istanza
- **WHEN** una classe `c` ha un metodo `func int m()` e un programma esegue `var c o := c()` e `o.m := nil` in un `try`
- **THEN** il `catch` riceve `m: a constant cannot be assigned` e `o.m()` funziona ancora

#### Scenario: metodo della propria classe assegnato in un metodo
- **WHEN** si compila una classe con `func int m()` e un metodo il cui corpo esegue `m := nil`
- **THEN** il compilatore segnala `'m' is a constant and cannot be assigned`

#### Scenario: metodo ereditato assegnato in una derivata
- **WHEN** una classe `b` ha `func int m()`, una classe `d(b)` ha `proc cambia()` il cui corpo esegue `m := nil`, e un programma esegue `d().cambia()` in un `try`
- **THEN** il programma compila e il `catch` riceve `m: a constant cannot be assigned`

#### Scenario: un attributo resta assegnabile
- **WHEN** una classe ha `var int x := 1` e un metodo che esegue `x := x + 1`, e un programma chiama il metodo e stampa `o.x`
- **THEN** stampa `2`

#### Scenario: enum di classe
- **WHEN** una classe `c` dichiara `enum stato on, off` e un programma esegue `c().stato := nil` in un `try`
- **THEN** il `catch` riceve `stato: a constant cannot be assigned`

### Requirement: Le dichiarazioni non cambiano il p-code
Rendere costanti questi nomi SHALL non richiedere pcode nuovi né cambiare il p-code emesso: un
sorgente che non li assegna produce lo stesso `.pcd` di prima.

#### Scenario: fixture esistenti
- **WHEN** si compila ogni `.cpl` di `test/` prima e dopo la change
- **THEN** i `.pcd` sono identici

### Requirement: Il costo delle chiamate non cambia
Le istruzioni eseguite (`Ir` di callgrind) per `fib(22)` e per un ciclo di sole chiamate di
metodo SHALL restare uguali entro il rumore; il costo aggiunto alla scrittura di un attributo da un
metodo SHALL essere misurato e documentato.

#### Scenario: callgrind
- **WHEN** si misurano con callgrind `fib(22)`, un ciclo di chiamate di metodo e un ciclo che scrive un attributo in un metodo, prima e dopo la change
- **THEN** i primi due sono invariati entro il rumore e la differenza del terzo è riportata in `AGENTS.md`
