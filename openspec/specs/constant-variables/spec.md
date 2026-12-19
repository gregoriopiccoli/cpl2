# constant-variables Specification

## Purpose
Definisce le variabili costanti di cpl2: la dichiarazione `const`, il divieto di assegnarle,
controllato dal compilatore dove il nome è visibile lessicalmente e dall'interprete negli altri
casi, e le loro interazioni con blocchi, cicli, referenze, `from` e sessione interattiva. Sono
costanti con le stesse regole anche i nomi dichiarati da `func`, `proc`, `class`, `type`, `enum` e
`import`, e i metodi e gli enum di una classe. Nel corpo di una classe `const` dichiara un
attributo costante: inizializzato per ogni istanza come un `var`, poi non più assegnabile.

## Requirements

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

#### Scenario: const in coda
- **WHEN** un programma esegue `var int k := 10, j := k + 1 const` e `? k, j`
- **THEN** stampa `1011`

### Requirement: Una costante ha sempre un valore
Ogni nome di una dichiarazione `const` SHALL avere un inizializzatore; altrimenti il compilatore
segnala `constant '<nome>' needs a value` e lo conta nel codice d'uscita.

#### Scenario: costante senza valore
- **WHEN** si compila `const int a := 1, b`
- **THEN** il compilatore segnala `constant 'b' needs a value` alla posizione di `b` e il codice d'uscita è 1

### Requirement: const in coda a var
`var <tipo> <lista> const` SHALL essere equivalente a `const <tipo> <lista>` in ogni contesto
(modulo, funzione, blocco, ciclo, corpo di una classe), con le stesse regole e gli stessi messaggi
di errore, e SHALL produrre lo stesso p-code. `const` in coda SHALL potersi combinare con `local`
in qualunque ordine.

#### Scenario: stesso p-code
- **WHEN** si compilano due sorgenti che differiscono solo per `const int a := 1, b := a + 1` al posto di `var int a := 1, b := a + 1 const`
- **THEN** i due `.pcd` sono identici

#### Scenario: stesso p-code in un blocco e in una funzione
- **WHEN** si compilano due sorgenti con una proc che contiene un `for` il cui corpo dichiara rispettivamente `const int d := i * 2` e `var int d := i * 2 const`
- **THEN** i due `.pcd` sono identici

#### Scenario: assegnazione dopo la dichiarazione
- **WHEN** si compila `var int k := 1 const` seguito da `k := 2`
- **THEN** il compilatore segnala `'k' is a constant and cannot be assigned` alla posizione di `k` nella seconda riga e il codice d'uscita è 1

#### Scenario: costante senza valore
- **WHEN** si compila `var int a := 1, b const`
- **THEN** il compilatore segnala `constant 'b' needs a value` alla posizione di `b` e il codice d'uscita è 1

#### Scenario: assegnazione nella stessa lista
- **WHEN** si compila `var int a := 1, b := (a := 2) const`
- **THEN** il compilatore segnala `'a' is a constant and cannot be assigned` alla posizione della seconda `a` e il codice d'uscita è 1, come per `const int a := 1, b := (a := 2)`

#### Scenario: attributo costante
- **WHEN** una classe `C` dichiara `var int id := prossimo() const` e un programma esegue `c.id := 1` su una sua istanza in un `try`
- **THEN** il `catch` riceve `id: a constant cannot be assigned`, e il `.pcd` è identico a quello con `const int id := prossimo()`

#### Scenario: con local, nei due ordini
- **WHEN** il modulo `m` dichiara `var int a := 1 const local` e `var int b := 2 local const`, e un programma esegue `import m` e legge `m.a` in un `try`
- **THEN** il `catch` riceve `a is local to module m`, e un'assegnazione `a := 3` nel modulo `m` è l'errore di compilazione `'a' is a constant and cannot be assigned`

### Requirement: Un modificatore di var non si ripete
In una dichiarazione `var`/`const`, `const` presente due volte (davanti e in coda, o due volte in
coda) SHALL essere l'errore di compilazione contato `'const' is repeated`; `local` presente due
volte SHALL essere `'local' is repeated`.

#### Scenario: const davanti e in coda
- **WHEN** si compila `const int k := 1 const`
- **THEN** il compilatore segnala `'const' is repeated` alla posizione del secondo `const` e il codice d'uscita è 1

#### Scenario: local ripetuto
- **WHEN** si compila `var int k := 1 local const local`
- **THEN** il compilatore segnala `'local' is repeated` alla posizione del secondo `local` e il codice d'uscita è 1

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

### Requirement: Attributi costanti
`const <tipo> <nome> := <valore>, ...` nel corpo di una classe, fuori dai metodi, SHALL dichiarare
ogni nome come un attributo dell'istanza il cui inizializzatore è valutato per ogni istanza, come
quello di un attributo `var` (prima di `Init`, nell'ordine del testo, con le stesse visibilità), e
che dopo l'inizializzazione non si può più assegnare. Letto dalla classe SHALL valere `nil`.

#### Scenario: un valore per istanza
- **WHEN** un programma dichiara una func `prossimo()` che restituisce un contatore e lo incrementa, una classe `C` con `const int id := prossimo()`, e stampa `C().id` due volte
- **THEN** stampa `0` e poi `1`

#### Scenario: attributi precedenti e lettura da un metodo
- **WHEN** una classe dichiara `const int id := prossimo()` e `const int doppio := id * 2` e un metodo che restituisce `id + doppio`, e il programma lo chiama sulla seconda istanza creata
- **THEN** la chiamata restituisce `3`

#### Scenario: classe generica
- **WHEN** un programma dichiara `class [T] G` con `const any tipo := T` e stampa `G[int]().tipo` e `G[str]().tipo`
- **THEN** stampa `int` e `str`

#### Scenario: lettura dalla classe
- **WHEN** una classe `C` dichiara `const int id := 1` e il programma stampa `C.id`
- **THEN** stampa `nil`

#### Scenario: const in un metodo resta locale al metodo
- **WHEN** un metodo di una classe dichiara `const int k := 1` e restituisce `k`
- **THEN** il programma compila e la chiamata restituisce `1`

#### Scenario: attributo costante local
- **WHEN** una classe dichiara `const str s := "s" local` e un suo metodo restituisce `s`, e il programma chiama il metodo e poi legge `C().s`
- **THEN** il metodo restituisce `s` e la lettura è l'errore a runtime `s is local to class <m>.C`

#### Scenario: un inizializzatore che fallisce
- **WHEN** una classe dichiara `const int k := 1 div 0` e il programma crea un'istanza
- **THEN** la costruzione si ferma con `integer division by zero` sulla riga della dichiarazione

### Requirement: Il valore di un attributo costante si dà solo nella dichiarazione
Un attributo costante SHALL ricevere il valore solo dal suo inizializzatore: senza valore il
compilatore SHALL segnalare `constant '<nome>' needs a value`, e un'assegnazione con il nome nudo
in un metodo, `Init` compreso, SHALL essere l'errore di compilazione `'<nome>' is a constant and
cannot be assigned`; entrambi contati nel codice d'uscita.

#### Scenario: attributo costante senza valore
- **WHEN** si compila `class C`, `const int k`, `end`
- **THEN** il compilatore segnala `constant 'k' needs a value` e il codice d'uscita è 1

#### Scenario: assegnazione in Init
- **WHEN** si compila una classe con `const int MAX := 100` e `proc Init()` che esegue `MAX := 5`
- **THEN** il compilatore segnala `'MAX' is a constant and cannot be assigned` alla posizione di `MAX` e il codice d'uscita è 1

### Requirement: Le scritture di un attributo costante sono rifiutate a runtime
Un'assegnazione qualificata a un attributo costante (`o.k := v` su un'istanza, `C.k := v` sulla
classe, `this.k := v` in un metodo) SHALL essere l'errore a runtime `<nome>: a constant cannot be
assigned`, anche su un'istanza di una classe derivata.

#### Scenario: scrittura su un'istanza
- **WHEN** un programma esegue `c.id := 1` con `c` istanza di una classe con `const int id := 0`
- **THEN** l'esecuzione si ferma con `id: a constant cannot be assigned`

#### Scenario: scrittura sulla classe
- **WHEN** un programma esegue `C.id := 1`
- **THEN** l'esecuzione si ferma con `id: a constant cannot be assigned`

#### Scenario: scrittura con this
- **WHEN** un metodo di una classe con `const int k := 5` esegue `this.k := 6`
- **THEN** l'esecuzione si ferma con `k: a constant cannot be assigned`

#### Scenario: scrittura su un'istanza derivata
- **WHEN** `D` deriva da `C`, che dichiara `const int id := 0`, e un programma esegue `D().id := 1`
- **THEN** l'esecuzione si ferma con `id: a constant cannot be assigned`

### Requirement: Ereditarietà di un attributo costante
Un attributo costante SHALL essere ereditato dalle classi derivate come attributo costante, con il
suo inizializzatore eseguito per le istanze della derivata prima di quelli della derivata; una
classe derivata che dichiara un membro con lo stesso nome SHALL essere l'errore della
ridefinizione di un attributo, alla fine del corpo della classe.

#### Scenario: attributo ereditato
- **WHEN** `D` deriva da `C`, che dichiara `const int id := 7`, e `D` dichiara `const int altro := id + 1000`, e un programma stampa `D().id` e `D().altro`
- **THEN** stampa `7` e `1007`

#### Scenario: ridefinizione nella derivata
- **WHEN** `D` deriva da `C`, che dichiara `const int MAX := 100`, e `D` dichiara `const int MAX := 200`
- **THEN** la costruzione di `D` si ferma con `class <m>.D: attribute 'MAX' already defined in base class <m>.C`

### Requirement: Niente attributi costanti in un with
Una dichiarazione `const` dentro un `with` di un corpo di classe SHALL essere l'errore di
compilazione `a constant attribute cannot be inside a with`, contato nel codice d'uscita.

#### Scenario: attributo costante in uno stato
- **WHEN** si compila una classe con `with ok Aperto`, `const int k := 1`, `end`
- **THEN** il compilatore segnala `a constant attribute cannot be inside a with` e il codice d'uscita è 1

### Requirement: Il const congela il valore
Dichiarare una costante (`const`, `var ... const`, un attributo costante) SHALL congelare il valore:
un array, un dict o un'istanza, e ricorsivamente gli elementi, i valori, gli attributi e gli elementi
delle tuple che contengono, diventano immutabili per sempre. Numeri, stringhe, bool, date, tuple
(gia' immutabili), funzioni, classi, tipi, moduli, enum e `File` SHALL restare come sono (le tuple
congelano il loro contenuto).

#### Scenario: modificare un array costante
- **WHEN** un programma esegue `const array[int] a := [1,2]` e poi `a[0] := 9`
- **THEN** il programma si ferma con `array: the value is constant and cannot be modified`

#### Scenario: un metodo built-in che modifica
- **WHEN** un programma esegue `const array[int] a := [1,2]` e poi `a.Append(3)`
- **THEN** il programma si ferma con `Append: the value is constant and cannot be modified`

#### Scenario: contenuto annidato
- **WHEN** un programma esegue `const any m := [[1], {"k": 2}]` e poi `m[0][0] := 5` (o `m[1]["k"] := 3`)
- **THEN** il programma si ferma con `array: the value is constant and cannot be modified` (o `dict: ...`)

#### Scenario: leggere resta permesso
- **WHEN** un programma esegue `const array[int] a := [1,2]` e `? a[0] + a.Len`
- **THEN** stampa `3`

### Requirement: Il congelamento vale per ogni alias
Il congelamento SHALL essere una proprieta' del valore, non del nome: ogni nome, parametro o
contenitore che porta lo stesso valore SHALL vederlo immutabile, anche se era stato preso prima della
dichiarazione costante. Il congelamento SHALL NOT essere reversibile.

#### Scenario: alias preso prima
- **WHEN** un programma esegue `var array[int] b := [1]`, `const array[int] c := b` e poi `b[0] := 2`
- **THEN** il programma si ferma con `array: the value is constant and cannot be modified`

#### Scenario: parametro
- **WHEN** una `proc azzera(array[int] v)` esegue `v[0] := 0` ed e' chiamata con un array costante
- **THEN** il programma si ferma con `array: the value is constant and cannot be modified`

### Requirement: Un'istanza costante non si modifica
Un'istanza congelata SHALL rifiutare ogni scrittura di un attributo, dall'esterno (`o.x := 1`) e dai
suoi metodi (`x := 1`, `this.x := 1`, anche attraverso `Storeslice` o un `set_X`), con l'errore
`x: the instance is constant and cannot be modified`. Leggere attributi e chiamare metodi che non
scrivono SHALL restare permesso.

#### Scenario: un metodo che scrive
- **WHEN** la classe `C` ha `var int n` e `proc incr()` con `n := n + 1`, e il programma esegue `const C k := C()` e `k.incr()`
- **THEN** il programma si ferma con `n: the instance is constant and cannot be modified`

#### Scenario: attributo costante di un altro oggetto
- **WHEN** la classe `D` ha l'attributo costante `const array[int] v := [1]` e un metodo esegue `v.Append(2)`
- **THEN** il metodo si ferma con `Append: the value is constant and cannot be modified`

### Requirement: Le scritture sui valori non costanti non pagano
Le scritture su array, dict e istanze non congelati SHALL costare al massimo un test in piu'; le
scritture sugli attributi di istanze non congelate SHALL NOT costare niente in piu' (callgrind su
`fib(22)`, un ciclo di metodi, un ciclo di `o.x :=` e uno di `a[i] :=`).

#### Scenario: misura
- **WHEN** si misurano con callgrind i quattro programmi prima e dopo la change
- **THEN** `fib(22)`, il ciclo di metodi e il ciclo di `o.x :=` hanno le stesse istruzioni per giro, il ciclo di `a[i] :=` al massimo un paio in piu' per scrittura

### Requirement: La copia di una costante e' modificabile
La copia fatta da `Clone()` di un valore congelato (un array, un dict, una tupla o un'istanza
raggiunti da una costante) SHALL NOT essere congelata, in nessuna sua parte; l'originale resta
congelato.

#### Scenario: modificare la copia di una costante
- **WHEN** il programma esegue `const array[any] K := [1, [2]]`, `var array[any] c := K.Clone()`, `c[1].Append(3)`, `c[0] := 9`, `? c, " ", K`
- **THEN** stampa `[9,[2,3]] [1,[2]]`

#### Scenario: l'originale resta congelato
- **WHEN** dopo lo scenario precedente il programma esegue `K[1].Append(3)`
- **THEN** l'esecuzione si ferma con `Append: the value is constant and cannot be modified`
