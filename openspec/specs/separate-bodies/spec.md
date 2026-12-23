# separate-bodies Specification

## Purpose
Il corpo di una func, di una proc o di un metodo scritto lontano dalla firma: la dichiarazione finisce con
`...` e più avanti nello stesso sorgente `... func f` o `... proc C.m` dà il corpo. Così una classe o un
modulo si leggono come un elenco di firme, senza cambiare il comportamento del programma.

## Requirements

### Requirement: Dichiarazione con il corpo separato
Una func, una proc o un metodo SHALL poter finire la riga di firma con `...`, dopo i modificatori, `<f>`
e la freccia dei contratti. Il corpo SHALL essere dato più avanti nello stesso sorgente, al livello del
modulo, da `... func <nome>` o `... proc <nome>` fino a `end`; per un metodo il nome è
`<Classe>.<metodo>`.

#### Scenario: una func del modulo
- **WHEN** un programma contiene `func int doppio(int i) ...`, poi `... func doppio`, `result := i + i`, `end` e `? doppio(4)`
- **THEN** stampa `8`

#### Scenario: un metodo
- **WHEN** la classe `aaa` dichiara `var int i` e `proc Init(int _i) ...`, e dopo la classe ci sono `... proc aaa.Init`, `i := _i`, `end` e `? aaa(3).i`
- **THEN** stampa `3`

### Requirement: Il nome di un metodo ripreso
`<Classe>` SHALL essere la classe del sorgente che contiene la dichiarazione con `...`, scritta senza
parametri di tipo anche quando la classe o il metodo sono generici, e senza nominare lo stato `with` in
cui il metodo è dichiarato. Un metodo soltanto ereditato SHALL essere un errore di compilazione.

#### Scenario: classe generica
- **WHEN** `class [T] pila` dichiara `proc metti(T x) ...` e il corpo è `... proc pila.metti` con `? T, " ", x`
- **THEN** `pila[int]().metti(3)` stampa `int 3`

#### Scenario: metodo in uno stato
- **WHEN** `Conto` dichiara `proc preleva(int! n) ...` dentro `with saldo > 0 Attivo` e il corpo è `... proc Conto.preleva`
- **THEN** su un conto con saldo 0 la chiamata si ferma con `preleva: the instance is not in state m.Conto.Attivo`

#### Scenario: metodo soltanto ereditato
- **WHEN** `Animale` dichiara `func str descrivi() ...`, `Cane` deriva da `Animale` senza ridefinirlo e un corpo è `... func Cane.descrivi`
- **THEN** il compilatore riporta `Cane.descrivi is not declared with '...'`

### Requirement: Stesso comportamento del corpo sul posto
Una funzione con il corpo separato SHALL comportarsi come se il corpo fosse scritto nella
dichiarazione, con gli stessi nomi visibili: parametri, membri e basi della classe, parametri di tipo,
nomi del modulo. SHALL potersi chiamare subito dopo la dichiarazione.

#### Scenario: chiamata prima del corpo
- **WHEN** un programma contiene `func int f() ...`, `? f()`, `... func f`, `result := 1`, `end`
- **THEN** stampa `1`

#### Scenario: metodo generico in una classe derivata
- **WHEN** un metodo con il corpo separato usa il parametro di tipo della sua classe e `inherited()`
- **THEN** il risultato è quello dello stesso metodo scritto sul posto

#### Scenario: riga di un errore
- **WHEN** un'istruzione alla riga 9 del corpo separato solleva un errore a runtime
- **THEN** l'errore riporta la riga 9

#### Scenario: nomi bloccati
- **WHEN** il corpo separato di `A.p` usa la variabile del modulo `x` e una derivata di `A` dichiara l'attributo `x`
- **THEN** la derivata è rifiutata con `name 'x' is blocked by class`

### Requirement: Modificatori e contratti nella dichiarazione
`pure`, `local`, `<f>`, la freccia dei contratti e lo stato `with` SHALL valere per il corpo separato
come sono scritti nella dichiarazione. I `pre` e i `post` SHALL essere ammessi in testa e in fondo al
corpo separato.

#### Scenario: freccia
- **WHEN** il modulo `m` dichiara alla riga 1 `func int f(int! n) n > 0 >> result > n ...`, il corpo assegna `result := n` e si esegue `? f(1)`
- **THEN** l'esecuzione si ferma con `post: result > n`

#### Scenario: func pura
- **WHEN** la dichiarazione è `pure` e il corpo separato legge una variabile del modulo `x`
- **THEN** il compilatore riporta `'x' is a module variable: a pure func cannot read it`

### Requirement: Errori di abbinamento
Il compilatore SHALL riportare come errori contati una dichiarazione con `...` senza corpo, un secondo
corpo per la stessa dichiarazione, un corpo che non riprende nessuna dichiarazione precedente con `...`
e un corpo di genere diverso (`func`/`proc`).

#### Scenario: corpo mancante
- **WHEN** un sorgente contiene solo `func int f() ...`
- **THEN** il compilatore esce con codice 1 e riporta `f has no body: '... func f' is missing` alla riga della dichiarazione

#### Scenario: corpo doppio
- **WHEN** `... func f` compare due volte
- **THEN** alla seconda il compilatore riporta `f already has a body`

#### Scenario: nessuna dichiarazione
- **WHEN** un sorgente contiene `... func g`, `end` senza una dichiarazione di `g` con `...`
- **THEN** il compilatore riporta `g is not declared with '...'`

#### Scenario: genere diverso
- **WHEN** `f` è dichiarata `func int f() ...` e ripresa con `... proc f`
- **THEN** il compilatore riporta `f is declared as a func`

### Requirement: Corpo separato nella sessione interattiva
Con `--repl` un pezzo senza errori in cui manca il corpo di una dichiarazione con `...` SHALL essere
incompleto (codice d'uscita 2), così la sessione continua a leggere finché il corpo arriva.

#### Scenario: corpo nelle righe seguenti
- **WHEN** in una sessione si scrivono `func int f(int i) ...`, `... func f`, `  result := i`, `end`, `? f(2)`
- **THEN** la sessione stampa `2`

### Requirement: Formato e sorgenti esistenti invariati
Il corpo separato SHALL usare solo pcode esistenti, senza cambiare la versione del p-code. I sorgenti
che non lo usano SHALL produrre lo stesso `.pcd` di prima.

#### Scenario: sorgenti esistenti
- **WHEN** si ricompilano le fixture esistenti
- **THEN** ogni `.pcd` è identico a quello del compilatore precedente
