# qualified-access Specification

## Purpose

Definisce l'accesso qualificato `e.nome` (pcode `LOADX`/`STOREX`) a moduli importati,
istanze e classi, e garantisce che la cache in linea per riga di p-code non cambi mai il
risultato rispetto all'accesso per nome.

## Requirements

### Requirement: LOADX restituisce il valore del nome nel contenitore
`LOADX nome` SHALL sostituire il valore in cima alla pila con il risultato dell'accesso per
nome su quel valore: il nome di un modulo (o, risalendo, un builtin), il membro di
un'istanza (materializzato al primo accesso, un metodo legato all'istanza), il membro di una
classe (un metodo non legato per i metodi). Un nome assente SHALL dare gli stessi errori di oggi.

#### Scenario: nome di un modulo importato
- **WHEN** il modulo `modq` dichiara `var int cont := 1` e il programma esegue `? modq.cont`
- **THEN** stampa `1`

#### Scenario: builtin raggiunto tramite un modulo
- **WHEN** il programma esegue `? modq.typecheck`
- **THEN** stampa `<func bool builtin.typecheck(bool on) -- built-in>`

#### Scenario: metodo di una classe
- **WHEN** `class A` dichiara `func int get()` e il programma esegue `? A.get`
- **THEN** stampa il metodo non legato `<unbound methf int <modulo>.A.get() -- pcode>`

#### Scenario: nome assente in un'istanza
- **WHEN** di un'istanza di una classe senza `k` si legge `c.k`
- **THEN** l'esecuzione fallisce con `name 'k' not found in istance of class <modulo>.C`

### Requirement: STOREX assegna il nome nel contenitore
`STOREX nome` SHALL assegnare il valore in cima alla pila al nome nel contenitore sotto di
esso, lasciando il valore sulla pila, con le regole di `STORE`: promozione int -> float
secondo il tipo dichiarato, check di tipo con `--typecheck`, stessi errori per un nome assente.

#### Scenario: assegnamento a un nome di modulo
- **WHEN** il programma esegue `modq.cont := modq.cont+1` e poi `? modq.cont`
- **THEN** stampa `2`

#### Scenario: promozione su un nome di modulo
- **WHEN** `modq` dichiara `var float f := 0.5` e il programma esegue `modq.f := 3` e poi `? modq.f`
- **THEN** stampa `3.0`

#### Scenario: assegnamento rifiutato
- **WHEN** con `--typecheck` un'istanza ha `var int x` e il programma esegue `p.x := "a"`
- **THEN** l'esecuzione fallisce con `x: il valore a non e' compatibile con il tipo int`

### Requirement: La cache in linea non cambia il risultato
Ogni riga di p-code `LOADX`/`STOREX` MAY ricordare una posizione per evitare la ricerca per
nome, ma il risultato SHALL essere in ogni caso identico a quello dell'accesso per nome,
anche quando la stessa riga vede contenitori diversi (istanze di classi diverse, moduli
diversi, classi, valori che non sono contenitori).

#### Scenario: stessa riga, classi diverse
- **WHEN** `func int lx(any o)` contiene `result := o.x` ed e' chiamata con un'istanza di `A` (dove `x` e' il primo campo e vale 1) e poi con una di `B` (dove `x` e' il secondo campo e vale 2), poi di nuovo con `A`
- **THEN** restituisce `1`, `2`, `1`

#### Scenario: stessa riga, istanze nuove
- **WHEN** un ciclo crea a ogni giro una nuova istanza `p` e legge `p.x` dalla stessa riga
- **THEN** ogni lettura restituisce il valore del campo di quell'istanza, come oggi

#### Scenario: stessa riga, istanza e classe
- **WHEN** la stessa riga `? o.get` vede prima un'istanza di `A` e poi la classe `A`
- **THEN** stampa prima il metodo legato e poi il metodo non legato, come oggi
