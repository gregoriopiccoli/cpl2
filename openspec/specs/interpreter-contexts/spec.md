# interpreter-contexts Specification

## Purpose

Definisce come i contenitori di nomi dell'interprete (moduli, frame di proc/func/metodi,
classi, istanze, builtin) dichiarano, trovano, assegnano ed elencano i nomi, e garantisce
che ogni nome abbia una posizione stabile su cui i futuri accessi posizionali possano contare.

## Requirements

### Requirement: Ogni nome di un contenitore ha una posizione stabile
Un contenitore SHALL assegnare a ogni nome che vi entra (dichiarazione, parametro, simbolo
creato da IMPORT, campo materializzato in un'istanza, nome ereditato in una classe) una
posizione intera, in ordine di ingresso a partire da 0. Le posizioni SHALL crescere solo in
coda e un nome SHALL mantenere la sua posizione per tutta la vita del contenitore.

#### Scenario: posizioni in ordine di dichiarazione
- **WHEN** un frame dichiara nell'ordine `a`, `b`, `c`
- **THEN** le loro posizioni sono 0, 1 e 2

#### Scenario: un import non sposta i nomi gia' presenti
- **WHEN** un modulo dichiara `x`, poi esegue `import q1`, poi dichiara `y`
- **THEN** `x` ha posizione 0, `q1` posizione 1, `y` posizione 2, e `x` vale ancora quanto valeva prima dell'import

### Requirement: Valore e tipo dichiarato sono associati alla stessa posizione
Per ogni posizione il contenitore SHALL conservare il valore corrente e il tipo dichiarato
del nome. Leggere, assegnare e controllare il tipo per nome o per posizione SHALL dare lo
stesso risultato.

#### Scenario: assegnamento con check di tipo invariato
- **WHEN** con `--typecheck` si esegue `var int i := 1` e poi `i := "a"`
- **THEN** l'assegnamento e' rifiutato con lo stesso messaggio di oggi (`i: il valore a non e' compatibile con il tipo int`)

#### Scenario: promozione int -> float invariata
- **WHEN** si esegue `var float f := 1` e poi `? f`
- **THEN** viene stampato `1.0`, con e senza `--typecheck`

### Requirement: Dichiarare due volte lo stesso nome nello stesso contenitore e' un errore
Un contenitore SHALL rifiutare la dichiarazione di un nome gia' presente al suo livello,
come oggi, senza assegnargli una seconda posizione. Un nome uguale in un contenitore
esterno (superlevel) NON SHALL impedire la dichiarazione.

#### Scenario: ridichiarazione nello stesso livello
- **WHEN** un frame esegue `var int a` due volte
- **THEN** l'esecuzione fallisce con `name already in context`

#### Scenario: import di un nome gia' presente (first-wins)
- **WHEN** un modulo che ha gia' un simbolo `q1` esegue `import q1`
- **THEN** il simbolo esistente resta invariato e alla stessa posizione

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
La rappresentazione stampabile di un contenitore che elenca i suoi nomi (container
generico, istanza) SHALL elencarli in ordine di posizione, cioe' nell'ordine in cui sono
entrati, e non nell'ordine interno di una tabella hash. Per un'istanza i campi sono quelli
gia' materializzati, nell'ordine del loro primo accesso.

#### Scenario: stampa di un'istanza
- **WHEN** di un'istanza di `class P` (campi `x`, `nome`, `z`) si leggono `p.z` e poi `p.x`, e si esegue `? p`
- **THEN** viene stampato `<instance of <modulo>.P> (,int z (3),int x (1))`, sempre in quest'ordine

### Requirement: I frame riciclati ripartono vuoti
Un frame di proc/func/metodo restituito al riciclatore SHALL ripartire senza nomi, senza
valori e senza tipi, cosi' che la chiamata successiva assegni di nuovo le posizioni da 0.

#### Scenario: chiamate ripetute
- **WHEN** una func con un parametro e una variabile locale e' chiamata ricorsivamente molte volte (es. `fib(20)`)
- **THEN** il risultato e' lo stesso di oggi e ogni frame ha il parametro in posizione 0 e la variabile in posizione 1
