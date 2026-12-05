## ADDED Requirements

### Requirement: from importa nomi copiandone valore e tipo

`from <modulo> import <n1>, ..., <nk>` SHALL caricare il modulo come `import` (cache, moduli
nativi, percorso relativo) e dichiarare nel contesto corrente, nell'ordine della lista, ciascun
nome con il valore e il tipo dichiarato che ha nel modulo in quel momento. Il nome importato SHALL
essere una copia: un'assegnazione nell'importatore non cambia il modulo e viceversa.

#### Scenario: variabile e funzione
- **WHEN** il modulo `a` dichiara `var int x := 1` e `func int f(int k)` che restituisce `k+x`, e il programma esegue `from a import x, f`, `? x` e `? f(2)`
- **THEN** stampa `1` e `3`

#### Scenario: copia, non legame
- **WHEN** con `x` che vale `1` nel modulo `a`, il programma esegue `from a import x` e `import a`, poi `a.x := 7`, `? x`, `x := 5` e `? a.x`
- **THEN** stampa `1` e `7`

#### Scenario: tipo copiato
- **WHEN** con `--typecheck`, dopo `from a import x` con `x` dichiarata `int` nel modulo, il programma esegue `x := "s"`
- **THEN** l'esecuzione fallisce con `x: il valore s non e' compatibile con il tipo int`

#### Scenario: classe, enum e tipo
- **WHEN** il modulo dichiara una classe `C`, `enum colore rosso,verde` e `type int! intero`, e il programma li importa con `from`
- **THEN** il programma crea `C()`, stampa `colore.rosso` e usa `intero` come tipo come nel modulo

#### Scenario: modulo nativo
- **WHEN** il programma esegue `from time import Date` e `? (Date() is date)`
- **THEN** stampa `true`

### Requirement: from non crea il simbolo del modulo

`from <modulo> import ...` SHALL NOT dichiarare nel contesto corrente il simbolo del modulo:
solo i nomi elencati.

#### Scenario: modulo non visibile
- **WHEN** il programma esegue `from a import x` e poi `? a.x`
- **THEN** l'esecuzione fallisce con l'errore di nome non trovato per `a`

### Requirement: Errori di from

`from` SHALL fallire con `import failed: <modulo>` se il modulo non si carica; con
`from <modulo>: name '<nome>' not found` se il modulo non dichiara il nome o non gli ha ancora
assegnato un valore (i built-in visibili dal modulo non contano); con `name already in context`
se il nome e' gia' presente nel contesto corrente.

#### Scenario: nome assente
- **WHEN** il programma esegue `from a import z` e `a` non dichiara `z`
- **THEN** l'esecuzione fallisce con `from a: name 'z' not found`

#### Scenario: built-in non importabile
- **WHEN** il programma esegue `from a import At`
- **THEN** l'esecuzione fallisce con `from a: name 'At' not found`

#### Scenario: nome gia' presente
- **WHEN** il programma dichiara `var int x` e poi esegue `from a import x`
- **THEN** l'esecuzione fallisce con `name already in context`

#### Scenario: modulo mancante
- **WHEN** il programma esegue `from manca import x` e non esiste `manca.pcd`
- **THEN** l'esecuzione fallisce con `import failed: manca`

### Requirement: La lista di from contiene solo nomi semplici

Il compilatore SHALL accettare dopo `from <modulo> import` solo nomi semplici separati da
virgole; un nome puntato SHALL essere un errore di sintassi. Il nome del modulo SHALL poter
restare puntato.

#### Scenario: nome puntato
- **WHEN** si compila `from a import b.c`
- **THEN** il compilatore segnala un errore di sintassi e il codice di uscita e' 1

#### Scenario: modulo puntato
- **WHEN** si compila ed esegue `from d.m import x` con `d/m.pcd` che dichiara `x`
- **THEN** il programma usa `x` senza errori
