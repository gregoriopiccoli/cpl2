# class-attribute-init Specification

## Purpose
Gli inizializzatori degli attributi di una classe (`var T x := e` nel corpo) si valutano per ogni
istanza, prima del costruttore `Init`.

## Requirements

### Requirement: Un inizializzatore si valuta per ogni istanza
Per un attributo `var T x := e` di una classe, `e` SHALL essere valutata a ogni costruzione di
un'istanza, sull'istanza nuova, e non alla dichiarazione della classe; ogni istanza SHALL avere il
proprio valore.

#### Scenario: contenitore per istanza
- **WHEN** la classe `C` dichiara `var array[int] lista := []`, il programma crea `c1 := C()` e `c2 := C()` ed esegue `c1.lista.Append(7)`
- **THEN** `c1.lista` è `[7]` e `c2.lista` è `[]`

#### Scenario: un effetto per costruzione
- **WHEN** l'inizializzatore di un attributo chiama una func del modulo che incrementa un contatore e il programma crea tre istanze
- **THEN** il contatore vale 3, e vale 0 subito dopo la dichiarazione della classe

### Requirement: Gli inizializzatori girano prima di Init
Gli inizializzatori SHALL essere eseguiti nell'ordine del testo, prima quelli delle classi base
(nell'ordine della dichiarazione) e poi quelli della classe, ogni classe della gerarchia una volta sola
anche se arriva per due strade; `Init`, se c'è, SHALL essere chiamato dopo. Un errore in un
inizializzatore SHALL interrompere la costruzione senza chiamare `Init`.

#### Scenario: Init vede i valori iniziali
- **WHEN** la classe dichiara `var int x := 100` e `Init(int k)` stampa `x` e poi assegna `x := k`, e il programma esegue `C(5)`
- **THEN** `Init` stampa `100` e l'istanza ha `x` uguale a `5`

#### Scenario: prima la base
- **WHEN** la base `B` dichiara `var int b := 1`, la derivata `D(B)` dichiara `var int d := b + 1`, e il programma crea `D()`
- **THEN** `d` vale `2`

#### Scenario: diamante
- **WHEN** `L(B)` e `R(B)` derivano da `B`, `X(L, R)` deriva da entrambe, e l'inizializzatore di un attributo di `B` incrementa un contatore del modulo
- **THEN** creare `X()` incrementa il contatore una volta sola

### Requirement: Un inizializzatore vede ciò che vede un metodo
Un inizializzatore SHALL vedere gli attributi dell'istanza già inizializzati, i metodi della classe,
`this` e i nomi del modulo; non SHALL vedere i parametri di `Init`. Un attributo inizializzato più
avanti nel testo vale ancora `nil`.

#### Scenario: un altro attributo
- **WHEN** la classe dichiara `var int x := 3` e poi `var int doppio := x * 2`
- **THEN** in ogni istanza `doppio` vale `6`

#### Scenario: this e il modulo
- **WHEN** la classe dichiara `var any io := this` e `var int n := prossimo()`, con `prossimo` una func del modulo
- **THEN** in un'istanza `c`, `c.io` è `c` stessa e `n` è il valore restituito da `prossimo` per quella costruzione

### Requirement: La classe ha solo la dichiarazione
Un attributo con inizializzatore letto dalla classe (`C.x`) SHALL valere `nil`.

#### Scenario: lettura dalla classe
- **WHEN** la classe `C` dichiara `var int x := 100` e il programma esegue `? C.x`
- **THEN** stampa `nil`

### Requirement: Nessun costo senza inizializzatori
Le chiamate SHALL NOT eseguire istruzioni in più, e la costruzione di un'istanza di una classe senza
inizializzatori SHALL restare quella di prima salvo un controllo.

#### Scenario: callgrind
- **WHEN** si misura con callgrind `fib(22)` e un ciclo di chiamate di metodi, prima e dopo la modifica
- **THEN** il conteggio per chiamata non cresce
