## MODIFIED Requirements

### Requirement: Ogni nome di un contenitore ha una posizione stabile
Un contenitore SHALL assegnare a ogni nome che vi entra (dichiarazione, parametro, simbolo
creato da IMPORT, nome ereditato in una classe) una
posizione intera, in ordine di ingresso a partire da 0. Le posizioni SHALL crescere solo in
coda e un nome SHALL mantenere la sua posizione per tutta la vita del contenitore, salvo le
eccezioni del frame di una chiamata e dell'istanza di una classe.

#### Scenario: posizioni in ordine di dichiarazione
- **WHEN** un frame dichiara nell'ordine `a`, `b`, `c`
- **THEN** le loro posizioni sono 0, 1 e 2

#### Scenario: un import non sposta i nomi gia' presenti
- **WHEN** un modulo dichiara `x`, poi esegue `import q1`, poi dichiara `y`
- **THEN** `x` ha posizione 0, `q1` posizione 1, `y` posizione 2, e `x` vale ancora quanto valeva prima dell'import

#### Scenario: var in un ramo non eseguito
- **WHEN** `proc p(bool b)` contiene `if b` / `var int x := 1` / `end` e poi `var int y := 2`, ed e' chiamata con `false`
- **THEN** nel frame `y` ha posizione 2 (quella del testo) e la sua lettura compilata come `LOAD_LOCAL y 2` usa direttamente lo slot

## ADDED Requirements

### Requirement: Il frame di una chiamata usa il layout della funzione
Nel frame di una chiamata di func, proc o metodo le posizioni SHALL essere quelle del layout
della funzione: i parametri nell'ordine della firma, seguiti dai nomi dei `var` del corpo
nell'ordine del testo, indipendentemente dall'ordine di esecuzione.

#### Scenario: parametri prima dei var del corpo
- **WHEN** `func int f(int a, int b)` dichiara nel corpo `var int s := a+b` ed e' chiamata
- **THEN** nel frame `a`, `b` e `s` hanno posizione 0, 1 e 2, e la lettura di `s` compilata come `LOAD_LOCAL s 2` usa direttamente lo slot

#### Scenario: ordine del testo, non dell'esecuzione
- **WHEN** `proc p(bool b)` contiene `var int x := 1` dentro un `if b` e poi `var int y := 2`, ed e' chiamata con `true`
- **THEN** nel frame `x` ha posizione 1 e `y` posizione 2, come quando e' chiamata con `false`

### Requirement: Un'istanza usa le posizioni della sua classe
Le posizioni di un'istanza SHALL essere quelle della sua classe: i membri propri nell'ordine del
corpo, poi quelli ereditati, uguali per tutte le istanze della classe e indipendenti dall'ordine
in cui i membri vengono usati.

#### Scenario: stampa nell'ordine della classe
- **WHEN** `class P` dichiara `var int x := 1`, `var str nome := "a"` e `var int z := 3`, il programma crea `var P p := P()`, legge `p.z`, poi `p.x`, e stampa `? p`
- **THEN** stampa `<instance of <modulo>.P> (,int x (1),int z (3))`, con `x` prima di `z`

#### Scenario: stesse posizioni in ogni istanza
- **WHEN** due istanze della stessa classe usano i membri in ordine diverso
- **THEN** ogni membro ha la stessa posizione in entrambe
