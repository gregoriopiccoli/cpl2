# Spec Delta

## Purpose

Definisce le variabili costanti di cpl2: la dichiarazione `const`, il divieto di assegnarle,
controllato dal compilatore dove il nome è visibile lessicalmente e dall'interprete negli altri
casi, e le loro interazioni con blocchi, cicli, referenze, `from` e sessione interattiva.

## ADDED Requirements

### Requirement: Dichiarazione const
`const <tipo> <nome> := <valore>, ...` SHALL dichiarare ogni nome della lista come una variabile
del tipo dato, inizializzata con il suo valore, e da quel momento costante. Valgono le regole di
`var`: adattamento, controllo di tipo con `--typecheck`, `name already in context`, `local` in coda.

#### Scenario: dichiarazione e lettura
- **WHEN** un programma esegue `const int k := 10, j := k + 1` e `? k, j`
- **THEN** stampa `1011`

#### Scenario: promozione come var
- **WHEN** un programma esegue `const float f := 1` e `? f`
- **THEN** stampa `1.0`

#### Scenario: in una proc
- **WHEN** una proc dichiara `const str s := "a"` e stampa `s`, e il programma la chiama due volte
- **THEN** stampa `a` due volte senza errori

### Requirement: Una costante ha sempre un valore
Ogni nome di una dichiarazione `const` SHALL avere un inizializzatore; altrimenti il compilatore
segnala `constant '<nome>' needs a value` e lo conta nel codice d'uscita.

#### Scenario: costante senza valore
- **WHEN** si compila `const int a := 1, b`
- **THEN** il compilatore segnala `constant 'b' needs a value` alla posizione di `b` e il codice d'uscita è 1

### Requirement: La forma var ... const non esiste più
`const` in coda a una dichiarazione `var` SHALL essere un errore di sintassi.

#### Scenario: const in coda
- **WHEN** si compila `var int k := 10 const`
- **THEN** il compilatore segnala un errore di sintassi e il codice d'uscita è diverso da 0

### Requirement: Niente costanti nel corpo di una classe
Una dichiarazione `const` nel corpo di una classe, fuori dai metodi, SHALL essere un errore di
compilazione `const is not allowed in a class body`. Dentro il corpo di un metodo è ammessa.

#### Scenario: campo const
- **WHEN** si compila `class c`, `const int k := 1`, `end`
- **THEN** il compilatore segnala `const is not allowed in a class body` e il codice d'uscita è 1

#### Scenario: const in un metodo
- **WHEN** un metodo di una classe dichiara `const int k := 1` e restituisce `k`
- **THEN** il programma compila e la chiamata restituisce `1`

### Requirement: Il compilatore rifiuta le assegnazioni che vede
Quando il nome di una costante è risolto lessicalmente, il compilatore SHALL segnalare, contandoli
nel codice d'uscita: `k := ...`, `thismodule.k := ...` e l'uso di `k` come variabile di `for` o di
`for each` con `'k' is a constant and cannot be assigned`; `@k` come argomento con
`'k' is a constant and cannot be passed by reference`.

#### Scenario: assegnazione diretta
- **WHEN** si compila `const int k := 1` seguito da `k := 2`
- **THEN** il compilatore segnala `'k' is a constant and cannot be assigned` alla posizione di `k` nella seconda riga e il codice d'uscita è 1

#### Scenario: costante di modulo assegnata in una proc
- **WHEN** si compila `const int k := 1` e poi `proc p()`, `k := 2`, `end`
- **THEN** il compilatore segnala `'k' is a constant and cannot be assigned`

#### Scenario: thismodule
- **WHEN** si compila `const int k := 1` seguito da `thismodule.k := 2`
- **THEN** il compilatore segnala `'k' is a constant and cannot be assigned`

#### Scenario: variabile di un for
- **WHEN** si compila `const int i := 0` seguito da `for i := 1 to 3`, `end`
- **THEN** il compilatore segnala `'i' is a constant and cannot be assigned`

#### Scenario: variabile di un for each
- **WHEN** si compila `const any v := nil` seguito da `for each v in [1,2]`, `end`
- **THEN** il compilatore segnala `'v' is a constant and cannot be assigned`

#### Scenario: per referenza
- **WHEN** si compila `const int k := 1`, una `proc p(int@ x)` e la chiamata `p(@k)`
- **THEN** il compilatore segnala `'k' is a constant and cannot be passed by reference`

### Requirement: L'interprete rifiuta le assegnazioni che il compilatore non vede
Un'assegnazione a una costante che arriva all'interprete (accesso qualificato, nome usato prima
della sua dichiarazione, sessione interattiva, variabile di `for`/`for each` raggiunta per nome)
SHALL fallire con l'errore a runtime `<nome>: a constant cannot be assigned`, senza cambiare il
valore. Un `@<nome>` su una costante SHALL fallire con `@<nome>: a constant cannot be passed by reference`.

#### Scenario: accesso qualificato a un modulo
- **WHEN** il modulo `q` dichiara `const int k := 1` e un programma esegue `import q` e `q.k := 2` in un `try`
- **THEN** il `catch` riceve `k: a constant cannot be assigned`, e `? q.k` stampa poi `1`

#### Scenario: stessa riga, moduli diversi
- **WHEN** i moduli `q1` (con `var int k`) e `q2` (con `const int k := 1`) dichiarano `k` nella stessa posizione e un ciclo esegue `m.k := 5` sulla stessa riga con `m` prima `q1` e poi `q2`
- **THEN** la prima assegnazione riesce e la seconda fallisce con `k: a constant cannot be assigned`

#### Scenario: uso prima della dichiarazione
- **WHEN** un programma dichiara `proc p()`, `k := 5`, `end`, poi `const int k := 1`, poi chiama `p()` in un `try`
- **THEN** il `catch` riceve `k: a constant cannot be assigned` e `k` vale ancora `1`

#### Scenario: sessione interattiva
- **WHEN** `./interpreter -i` legge `const int k := 1`, poi `k := 2`, poi `? k`
- **THEN** stampa su stderr una riga che contiene `k: a constant cannot be assigned`, la sessione continua e stampa `1`

### Requirement: Il const è superficiale
Una costante SHALL impedire solo di cambiare il valore legato al nome: il contenuto di un array o
di un dict costante si può modificare.

#### Scenario: modificare un array costante
- **WHEN** un programma esegue `const array[int] a := [1,2]`, `a[0] := 9`, `a.Append(3)`, `? a`
- **THEN** stampa `[9,2,3]`

### Requirement: Costanti nei blocchi
Una costante dichiarata in un blocco SHALL seguire le regole delle variabili di blocco. In un
ciclo si dichiara di nuovo a ogni giro con il valore nuovo, senza errore.

#### Scenario: const nel corpo di un ciclo
- **WHEN** un `for i := 1 to 3` contiene `const int d := i * 2` e `? d`
- **THEN** stampa `2`, `4`, `6`

#### Scenario: assegnazione nel blocco
- **WHEN** si compila un `if true` che contiene `const int d := 1` e `d := 2`
- **THEN** il compilatore segnala `'d' is a constant and cannot be assigned`

### Requirement: from copia la costanza
`from m import k` con `k` costante in `m` SHALL dichiarare nell'importatore una costante.

#### Scenario: copia costante
- **WHEN** il modulo `m` dichiara `const int k := 1` e un programma esegue `from m import k` e poi `k := 2` in un `try`
- **THEN** il programma compila (il compilatore non conosce le costanti di `m`), il `catch` riceve `k: a constant cannot be assigned` e `k` vale ancora `1`

#### Scenario: copia non costante
- **WHEN** il modulo `m` dichiara `var int j := 1` e un programma esegue `from m import j`, `j := 2`, `? j`
- **THEN** stampa `2`, come prima della change

### Requirement: Le scritture veloci non pagano
Le assegnazioni a variabili non costanti SHALL avere lo stesso costo di prima: le istruzioni
eseguite (`Ir` di callgrind) per chiamata di `fib(22)` e per giro di un ciclo di chiamate di metodo
non cambiano.

#### Scenario: callgrind
- **WHEN** si misura con callgrind `fib(22)` e un ciclo di metodi prima e dopo la change
- **THEN** gli `Ir` per chiamata sono uguali entro il rumore
