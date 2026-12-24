# interpreter-contexts Specification

## Purpose

Definisce come i contenitori di nomi dell'interprete (moduli, frame di proc/func/metodi,
classi, istanze, builtin) dichiarano, trovano, assegnano ed elencano i nomi, e garantisce
che ogni nome abbia una posizione stabile su cui i futuri accessi posizionali possano contare.

## Requirements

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
- **WHEN** `class P` dichiara `var int x := 1`, `var str nome := "a"` e `var int z := 3`, il programma crea `var P p := P()`, legge `p.z`, poi `p.x`, assegna `p.nome := "b"` e stampa `? p.x, p.nome, p.z`
- **THEN** stampa `1b3`

#### Scenario: stesse posizioni in ogni istanza
- **WHEN** due istanze della stessa classe usano i membri in ordine diverso
- **THEN** ogni membro ha la stessa posizione in entrambe

### Requirement: Valore e tipo dichiarato sono associati alla stessa posizione
Per ogni posizione il contenitore SHALL conservare il valore corrente e il tipo dichiarato
del nome. Leggere, assegnare e controllare il tipo per nome o per posizione SHALL dare lo
stesso risultato.

#### Scenario: assegnamento con check di tipo invariato
- **WHEN** con `--typecheck` si esegue `var int i := 1` e poi `i := "a"`
- **THEN** l'assegnamento e' rifiutato con lo stesso messaggio di oggi (`i: value a is not compatible with type int`)

#### Scenario: promozione int -> float invariata
- **WHEN** si esegue `var float f := 1` e poi `? f`
- **THEN** viene stampato `1.0`, con e senza `--typecheck`

### Requirement: Un nome gia' presente nello stesso contenitore non si dichiara di nuovo
Un contenitore SHALL rifiutare la dichiarazione di un nome gia' presente al suo livello, con
`var` o con il simbolo creato da `import`, con l'errore `<nome>: name already in context` e senza
assegnargli una seconda posizione. Un nome uguale in un contenitore esterno (superlevel) NON
SHALL impedire la dichiarazione.

#### Scenario: ridichiarazione nello stesso livello
- **WHEN** un frame esegue `var int a` due volte, fuori dai blocchi
- **THEN** l'esecuzione fallisce con `a: name already in context`

#### Scenario: import di un nome gia' presente
- **WHEN** un modulo che ha gia' un simbolo `q1` esegue `import q1`
- **THEN** l'esecuzione fallisce con `q1: name already in context`

#### Scenario: un nome del superlevel non impedisce la dichiarazione
- **WHEN** un frame di una func dichiara `var int x` e il modulo ha gia' un `x`
- **THEN** la dichiarazione riesce e il frame ha il suo `x`

### Requirement: Ricerca e assegnamento per nome mantengono la catena attuale
Un nome non presente in un contenitore SHALL essere cercato e assegnato lungo la stessa
catena di oggi (frame -> istanza per i metodi -> home/modulo -> builtin), con gli stessi
errori per i nomi non trovati.

#### Scenario: nome del modulo letto da una funzione
- **WHEN** una func legge un nome dichiarato nel modulo che la contiene
- **THEN** ottiene il valore del modulo, come oggi

#### Scenario: nome inesistente
- **WHEN** un programma legge un nome mai dichiarato
- **THEN** viene stampato `<nome> name not found` e l'esecuzione fallisce, come oggi

### Requirement: Il contenuto di un contenitore si stampa in ordine di posizione
La rappresentazione stampabile di un contenitore che elenca i suoi nomi (il container
generico) SHALL elencarli in ordine di posizione, e non nell'ordine interno di una tabella hash.
Un'istanza SHALL NOT elencare i suoi membri: se la sua classe non definisce `Print`, si stampa `<instance of <modulo>.<Classe>>`, con la
classe qualificata dal modulo che la dichiara, qualunque membro sia stato letto, assegnato o
inizializzato.

#### Scenario: stampa di un'istanza
- **WHEN** di un'istanza di `class P` del modulo `m` (campi `x`, `nome`, `z`) si leggono `p.z` e poi `p.x`, e si esegue `? p`
- **THEN** viene stampato `<instance of m.P>`

#### Scenario: stampa di un'istanza appena creata
- **WHEN** il modulo `m` esegue `? P()`
- **THEN** viene stampato `<instance of m.P>`, la stessa riga di un'istanza di cui sono stati usati i membri

#### Scenario: stampa di un'istanza di una classe derivata
- **WHEN** `class D(A)` e' dichiarata nel modulo `m`, e di un'istanza di `D` si chiamano metodi, si leggono e si assegnano campi propri ed ereditati, e si esegue `? d`
- **THEN** viene stampato `<instance of m.D>`

#### Scenario: istanza in un messaggio d'errore
- **WHEN** nel modulo `m`, con `--typecheck`, si assegna un'istanza di `A` con il campo `a` gia' letto a una variabile dichiarata `D`, con `D` classe non legata ad `A`
- **THEN** il messaggio e' `<nome>: value <instance of m.A> is not compatible with type <class m.D>`, senza la lista dei campi

### Requirement: I frame riusati ripartono vuoti
Un frame di proc/func/metodo restituito alla sua pila (una pila LIFO per tipo di frame, fuori dal
ciclo del GC) alla fine della chiamata SHALL ripartire senza nomi dichiarati,
senza valori e senza tipi. Alla chiamata successiva SHALL essere dimensionato sul layout della
funzione chiamata, che puo' essere diversa da quella della chiamata precedente.

#### Scenario: chiamate ripetute
- **WHEN** una func con un parametro e una variabile locale e' chiamata ricorsivamente molte volte (es. `fib(20)`)
- **THEN** il risultato e' lo stesso di oggi e ogni frame ha il parametro in posizione 0 e la variabile in posizione 1

#### Scenario: frame riusato da un'altra funzione
- **WHEN** si chiama `proc p(int a)` con `var int x`, poi `proc q()` con `var str s`, poi di nuovo `p`
- **THEN** in ogni chiamata il frame contiene solo i nomi della funzione chiamata, ciascuno nella posizione del suo layout

### Requirement: Un nome del layout non ancora dichiarato resta invisibile
In un frame, un nome del layout il cui `var` non e' ancora stato eseguito (o il cui parametro
non e' ancora stato inizializzato) SHALL comportarsi come se non fosse nel frame: la lettura e
l'assegnamento per nome proseguono nel `superlevel`, il nome non conta come dichiarato nel
contesto corrente e la sua dichiarazione SHALL essere accettata una volta sola. Fanno eccezione
le variabili di blocco (`BLOCK_VAR`/`BLOCK_VAR_STORE`, vedi block-scope), che si ridichiarano a ogni
esecuzione.

#### Scenario: lettura prima del var
- **WHEN** il modulo dichiara `var int x := 7` e una proc esegue `? x` prima di `var int x := 1`, poi `? x`
- **THEN** stampa `7` e poi `1`, come oggi

#### Scenario: var eseguito due volte
- **WHEN** il corpo di una proc, fuori dai blocchi, contiene due volte `var int k` e la proc e' chiamata
- **THEN** la seconda dichiarazione fallisce con `k: name already in context`

#### Scenario: var nel corpo di un ciclo
- **WHEN** un `var int k` sta nel corpo di un `while` che gira due volte, seguito da `? k` e `k := t`
- **THEN** il corpo e' un blocco, `k` e' una variabile di blocco (`BLOCK_VAR`) che si ridichiara a ogni giro: stampa `nil` due volte, senza errori

#### Scenario: for su un nome non ancora dichiarato
- **WHEN** in una proc `for i := 1 to 3` precede `var int i`
- **THEN** il `for` fallisce perche' `i` non e' dichiarata nel contesto corrente, come oggi

#### Scenario: default che legge un parametro successivo
- **WHEN** `proc p(int a:=b, int b:=1)` e' chiamata senza argomenti e il modulo non ha `b`
- **THEN** la valutazione del default di `a` fallisce con `b name not found`, come oggi

### Requirement: Le istanze di una classe hanno le posizioni della classe
Ogni istanza SHALL avere, per ogni nome della classe (campi e metodi, propri ed ereditati),
la stessa posizione che il nome ha nella classe, uguale per tutte le istanze. Un nome non
ancora materializzato SHALL restare invisibile come oggi; alla prima lettura o assegnamento
SHALL prendere valore e tipo dalla stessa posizione della classe.

#### Scenario: due istanze, accessi in ordine diverso
- **WHEN** di due istanze della stessa classe con campi `a` e `b` si legge prima `a` nella prima e prima `b` nella seconda
- **THEN** in entrambe `a` ha la posizione 0 e `b` la posizione 1

#### Scenario: valori indipendenti per istanza
- **WHEN** si assegna `c1.a := 5` e poi si legge `c2.a` di un'altra istanza della stessa classe
- **THEN** `c2.a` vale il valore iniziale della classe, come oggi

#### Scenario: metodo legato all'istanza
- **WHEN** si chiama `c.get()` dove `get` legge il campo `a`
- **THEN** il risultato e' il valore di `a` di quell'istanza, come oggi

### Requirement: Il frame di una chiamata vive solo durante la chiamata
Il frame di una chiamata di func, proc o metodo SHALL esistere, con i suoi nomi e valori, solo
dall'inizio della chiamata al suo ritorno, anche quando la chiamata termina con un errore. I
frame SHALL essere riusati in ordine di annidamento delle chiamate; un frame inattivo NON SHALL
contenere valori, e alla fine del programma nessun frame SHALL risultare ancora bloccato.

#### Scenario: ricorsione profonda
- **WHEN** si esegue una func ricorsiva fino a profondita' 500 che a ogni livello somma il proprio parametro al risultato della chiamata interna
- **THEN** il risultato e' lo stesso di oggi

#### Scenario: chiamate annidate di tipi diversi
- **WHEN** un metodo chiama una func, che chiama una proc, che chiama un altro metodo, e ognuno ha parametri e `var` propri
- **THEN** ogni livello legge e assegna solo i propri nomi e, al ritorno, il chiamante ritrova i suoi valori invariati

#### Scenario: default che chiama una funzione
- **WHEN** `proc p(int a, int b:=f(a))` e' chiamata con un solo argomento e `f` dichiara un proprio `var`
- **THEN** `b` vale `f(a)` e `a` non viene alterato dalla chiamata di `f`

#### Scenario: nessun frame bloccato alla fine
- **WHEN** si esegue un programma con chiamate ricorsive usando `--gc`
- **THEN** l'elenco finale degli oggetti ancora bloccati non contiene frame
