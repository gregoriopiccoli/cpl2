# Spec Delta

## MODIFIED Requirements

### Requirement: Ogni nome di un contenitore ha una posizione stabile
Un contenitore SHALL assegnare a ogni nome che vi entra (dichiarazione, parametro, simbolo
creato da IMPORT, nome ereditato in una classe) una
posizione intera, in ordine di ingresso a partire da 0. Le posizioni SHALL crescere solo in
coda e un nome SHALL mantenere la sua posizione per tutta la vita del contenitore.
Fa eccezione il frame di una chiamata di func, proc o metodo: le sue posizioni SHALL essere
quelle del layout della funzione, cioe' i parametri nell'ordine della firma seguiti dai nomi
dei `var` del corpo nell'ordine del testo, indipendentemente dall'ordine di esecuzione.
Fa eccezione anche l'istanza di una classe: le sue posizioni SHALL essere quelle della classe.

#### Scenario: posizioni in ordine di dichiarazione
- **WHEN** un frame dichiara nell'ordine `a`, `b`, `c`
- **THEN** le loro posizioni sono 0, 1 e 2

#### Scenario: un import non sposta i nomi gia' presenti
- **WHEN** un modulo dichiara `x`, poi esegue `import q1`, poi dichiara `y`
- **THEN** `x` ha posizione 0, `q1` posizione 1, `y` posizione 2, e `x` vale ancora quanto valeva prima dell'import

#### Scenario: var in un ramo non eseguito
- **WHEN** `proc p(bool b)` contiene `if b` / `var int x := 1` / `end` e poi `var int y := 2`, ed e' chiamata con `false`
- **THEN** nel frame `y` ha posizione 2 (quella del testo) e la sua lettura compilata come `LOAD_LOCAL y 2` usa direttamente lo slot

### Requirement: Il contenuto di un contenitore si stampa in ordine di posizione
La rappresentazione stampabile di un contenitore che elenca i suoi nomi (container
generico, istanza) SHALL elencarli in ordine di posizione, e non nell'ordine interno di una
tabella hash. Per un'istanza i campi sono quelli gia' materializzati, nell'ordine delle
posizioni della classe, indipendentemente dall'ordine in cui sono stati letti o assegnati.

#### Scenario: stampa di un'istanza
- **WHEN** di un'istanza di `class P` (campi `x`, `nome`, `z`) si leggono `p.z` e poi `p.x`, e si esegue `? p`
- **THEN** viene stampato `<instance of <modulo>.P> (,int x (1),int z (3))`, sempre in quest'ordine

#### Scenario: stampa di un'istanza di una classe derivata
- **WHEN** `class D(A)` dichiara `var int y` e `func int f()`, `A` dichiara `var int x`, `var str s` e `func int f()`, e di un'istanza di `D` si chiamano `d.f()` (che legge `y`), poi si leggono `d.s`, si assegna `d.x` e si esegue `? d`
- **THEN** i membri compaiono nell'ordine `y`, `f`, `x`, `s`: prima i propri nell'ordine del corpo, poi gli ereditati nell'ordine della base

## ADDED Requirements

### Requirement: Le istanze di una classe hanno le posizioni della classe
Ogni istanza SHALL avere, per ogni nome della classe (campi e metodi, propri ed ereditati),
la stessa posizione che il nome ha nella classe, uguale per tutte le istanze. Un nome non
ancora materializzato SHALL restare invisibile come oggi; alla prima lettura o assegnamento
SHALL prendere valore e tipo dalla stessa posizione della classe.

#### Scenario: due istanze, accessi in ordine diverso
- **WHEN** di due istanze della stessa classe con campi `a` e `b` si legge prima `a` nella prima e prima `b` nella seconda
- **THEN** in entrambe `a` ha la posizione 0 e `b` la posizione 1, e le due istanze si stampano con i campi nello stesso ordine

#### Scenario: valori indipendenti per istanza
- **WHEN** si assegna `c1.a := 5` e poi si legge `c2.a` di un'altra istanza della stessa classe
- **THEN** `c2.a` vale il valore iniziale della classe, come oggi

#### Scenario: metodo legato all'istanza
- **WHEN** si chiama `c.get()` dove `get` legge il campo `a`
- **THEN** il risultato e' il valore di `a` di quell'istanza, come oggi
