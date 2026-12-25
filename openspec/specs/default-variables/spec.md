# default-variables Specification

## Purpose
`var default` dichiara variabili e attributi che partono dal valore vuoto del loro tipo invece che da `nil`; gli attributi
che hanno ancora quel valore non vengono scritti da `Save`.

## Requirements

### Requirement: var default da' il valore vuoto del tipo
`var default T a, b` SHALL dichiarare ogni nome della lista col valore vuoto di `T`: `0` per `int`, `0.0` per `float`, `false` per `bool`, `""` per `str`,
`[]` per `array`, `{}` per `dict`. SHALL valere a livello di modulo, nei corpi, nei blocchi e nelle classi, e per `T!`, un alias o un tipo `with` il
valore SHALL essere quello del tipo base.

#### Scenario: numeri e stringhe
- **WHEN** il programma dichiara `var default int i, j` e `var default str s` ed esegue `? i, j, "[", s, "]"`
- **THEN** stampa `00[]`

#### Scenario: tipo che esclude nil
- **WHEN** il programma, eseguito con `--typecheck`, dichiara `var default int! n` ed esegue `? n`
- **THEN** stampa `0`

### Requirement: Il valore vuoto di date e ore
Il valore vuoto di `date` SHALL essere il 1 gennaio 2001, di `clocktime` la mezzanotte, di `datetime` la mezzanotte del 1 gennaio 2001, come nel vecchio cpl.

#### Scenario: una data
- **WHEN** il programma dichiara `var default date d` ed esegue `? d`
- **THEN** stampa `2001-01-01`

### Requirement: Un contenitore vuoto e' sempre nuovo
Ogni esecuzione della dichiarazione, e ogni istanza costruita, SHALL avere un contenitore proprio, marcato col tipo dichiarato.

#### Scenario: due istanze
- **WHEN** la classe `C` dichiara `var default array[int] a` e il programma esegue `c1.a.Append(7)` su una di due istanze
- **THEN** `c1.a` e' `[7]` e `c2.a` e' `[]`

#### Scenario: in un ciclo
- **WHEN** il corpo di un ciclo dichiara `var default array[int] a` ed esegue `a.Append(1)`
- **THEN** a ogni giro `a` ha un solo elemento

### Requirement: Un attributo default e' un attributo con inizializzatore
In una classe un attributo `var default` SHALL ricevere il valore nell'ordine del testo insieme agli altri inizializzatori, prima di `Init`, anche nelle
istanze di una classe derivata; letto dalla classe SHALL valere `nil`.

#### Scenario: visto da Init e dalla derivata
- **WHEN** la base dichiara `var default int n`, la derivata ha un `Init` che esegue `n := n + 1`, e il programma costruisce la derivata
- **THEN** `n` vale `1`

### Requirement: Tipi senza valore vuoto
Per ogni altro tipo (`any`, classi, enum, unioni, tuple, firme) la dichiarazione SHALL fallire a runtime con `<nome>: type <tipo> has no default value`; in
una classe generica il controllo SHALL avvenire quando la classe si istanzia.

#### Scenario: una classe
- **WHEN** il modulo `m` dichiara la classe `punto` e poi `var default punto p`
- **THEN** l'esecuzione fallisce, sulla riga della dichiarazione, con `p: type m.punto has no default value`

#### Scenario: parametro di tipo
- **WHEN** `class [T] cella` dichiara `var default T x` e il programma legge `cella[int]().x`
- **THEN** il valore e' `0`

### Requirement: default con un valore, const o with
Il compilatore SHALL rifiutare, contando l'errore, un valore iniziale in un `var default` (`a default variable cannot have a value`), `const` in coda (`'default' and
'const' cannot be used together`) e un attributo `default` dentro un `with` di classe (`an attribute inside a with cannot have an initializer`).

#### Scenario: valore iniziale
- **WHEN** il sorgente contiene `var default int i := 7`
- **THEN** la compilazione fallisce con `a default variable cannot have a value`

### Requirement: default resta un nome
`default` SHALL avere questo significato solo subito dopo `var`; in ogni altro punto SHALL essere un nome come gli altri.

#### Scenario: variabile chiamata default
- **WHEN** il programma esegue `var int default := 3` e `? default`
- **THEN** stampa `3`

### Requirement: Il p-code degli altri programmi non cambia
Un sorgente senza `var default` SHALL produrre lo stesso p-code di prima, e la versione del p-code SHALL restare la stessa.

#### Scenario: fixture esistenti
- **WHEN** si ricompilano i sorgenti di `test/` che non usano `var default`
- **THEN** ogni `.pcd` e' identico a quello prodotto prima
