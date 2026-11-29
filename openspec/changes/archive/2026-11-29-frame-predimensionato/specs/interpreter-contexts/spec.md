# Spec Delta

## MODIFIED Requirements

### Requirement: Ogni nome di un contenitore ha una posizione stabile
Un contenitore SHALL assegnare a ogni nome che vi entra (dichiarazione, parametro, simbolo
creato da IMPORT, campo materializzato in un'istanza, nome ereditato in una classe) una
posizione intera, in ordine di ingresso a partire da 0. Le posizioni SHALL crescere solo in
coda e un nome SHALL mantenere la sua posizione per tutta la vita del contenitore.
Fa eccezione il frame di una chiamata di func, proc o metodo: le sue posizioni SHALL essere
quelle del layout della funzione, cioe' i parametri nell'ordine della firma seguiti dai nomi
dei `var` del corpo nell'ordine del testo, indipendentemente dall'ordine di esecuzione.

#### Scenario: posizioni in ordine di dichiarazione
- **WHEN** un frame dichiara nell'ordine `a`, `b`, `c`
- **THEN** le loro posizioni sono 0, 1 e 2

#### Scenario: un import non sposta i nomi gia' presenti
- **WHEN** un modulo dichiara `x`, poi esegue `import q1`, poi dichiara `y`
- **THEN** `x` ha posizione 0, `q1` posizione 1, `y` posizione 2, e `x` vale ancora quanto valeva prima dell'import

#### Scenario: var in un ramo non eseguito
- **WHEN** `proc p(bool b)` contiene `if b` / `var int x := 1` / `end` e poi `var int y := 2`, ed e' chiamata con `false`
- **THEN** nel frame `y` ha posizione 2 (quella del testo) e la sua lettura compilata come `LOAD_LOCAL y 2` usa direttamente lo slot

### Requirement: I frame riciclati ripartono vuoti
Un frame di proc/func/metodo restituito al riciclatore SHALL ripartire senza nomi dichiarati,
senza valori e senza tipi. Alla chiamata successiva SHALL essere dimensionato sul layout della
funzione chiamata, che puo' essere diversa da quella della chiamata precedente.

#### Scenario: chiamate ripetute
- **WHEN** una func con un parametro e una variabile locale e' chiamata ricorsivamente molte volte (es. `fib(20)`)
- **THEN** il risultato e' lo stesso di oggi e ogni frame ha il parametro in posizione 0 e la variabile in posizione 1

#### Scenario: frame riusato da un'altra funzione
- **WHEN** si chiama `proc p(int a)` con `var int x`, poi `proc q()` con `var str s`, poi di nuovo `p`
- **THEN** in ogni chiamata il frame contiene solo i nomi della funzione chiamata, ciascuno nella posizione del suo layout

## ADDED Requirements

### Requirement: Un nome del layout non ancora dichiarato resta invisibile
In un frame, un nome del layout il cui `var` non e' ancora stato eseguito (o il cui parametro
non e' ancora stato inizializzato) SHALL comportarsi come se non fosse nel frame: la lettura e
l'assegnamento per nome proseguono nel `superlevel`, il nome non conta come dichiarato nel
contesto corrente e la sua dichiarazione SHALL essere accettata una volta sola.

#### Scenario: lettura prima del var
- **WHEN** il modulo dichiara `var int x := 7` e una proc esegue `? x` prima di `var int x := 1`, poi `? x`
- **THEN** stampa `7` e poi `1`, come oggi

#### Scenario: var eseguito due volte
- **WHEN** un `var int k` sta nel corpo di un `while` che gira due volte
- **THEN** la seconda esecuzione fallisce con `name already in context`, come oggi

#### Scenario: for su un nome non ancora dichiarato
- **WHEN** in una proc `for i := 1 to 3` precede `var int i`
- **THEN** il `for` fallisce perche' `i` non e' dichiarata nel contesto corrente, come oggi

#### Scenario: default che legge un parametro successivo
- **WHEN** `proc p(int a:=b, int b:=1)` e' chiamata senza argomenti e il modulo non ha `b`
- **THEN** la valutazione del default di `a` fallisce con `b name not found`, come oggi
