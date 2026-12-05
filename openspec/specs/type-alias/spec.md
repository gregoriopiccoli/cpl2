# type-alias Specification

## Purpose
Definisce gli alias di tipo di cpl2: `type <tipo> <nome>` da' un nome a un tipo gia'
esistente, il nome si usa ovunque si usi un tipo (anche qualificato tra moduli) e si comporta
in tutto e per tutto come il tipo sottostante, senza introdurre un tipo nuovo.

## Requirements

### Requirement: type dichiara un alias trasparente
`type <tipo> <nome>` al livello del modulo SHALL dichiarare `<nome>` nel contesto del modulo,
con valore l'oggetto tipo prodotto dalla valutazione di `<tipo>` e senza tipo dichiarato. Il
nome SHALL essere leggibile come qualunque nome di modulo e SHALL poter essere usato come tipo.

#### Scenario: dichiarazione e stampa del tipo
- **WHEN** il programma esegue `type array[int] int_a` e poi `? int_a`
- **THEN** stampa `array[int]`

#### Scenario: nome gia' presente
- **WHEN** il programma esegue `var int int_a := 1` e poi `type int int_a`
- **THEN** l'esecuzione fallisce con l'errore `name already in context`

#### Scenario: alias di un alias
- **WHEN** il programma esegue `type array[int] int_a`, poi `type int_a int_b`, stampa `? int_b` e dichiara `var int_b y := [1]` con `--typecheck`
- **THEN** stampa `array[int]` e l'assegnazione e' accettata, perche' entrambi i nomi valgono lo stesso oggetto tipo

### Requirement: il nome dell'alias si usa come tipo
Un alias SHALL essere accettato in ogni posizione che accetta un tipo: dichiarazione di
variabile, parametro, risultato di una func, elemento di array/dict/tuple, firma di proc/func,
alternativa di un'unione, `T!` (o `T not`) e operando di `is`.

#### Scenario: variabile e parametro
- **WHEN** con `--typecheck` il programma dichiara `type array[int] int_a`, esegue `var int_a x := [1,2]` e chiama `proc p(int_a v)` con `p([3])`
- **THEN** entrambe le assegnazioni sono accettate

#### Scenario: valore incompatibile con il tipo sottostante
- **WHEN** con `--typecheck` il programma dichiara `type array[int] int_a` ed esegue `var int_a x := 5`
- **THEN** l'esecuzione fallisce con `x: il valore 5 non e' compatibile con il tipo array[int]`

#### Scenario: unione e not
- **WHEN** con `--typecheck` il programma dichiara `type int|str u` e `type int not positivo` ed esegue `var u x := "a"` e `var positivo n := nil`
- **THEN** la prima assegnazione e' accettata e la seconda fallisce come per gli altri tipi `T!`

#### Scenario: is e contenitori
- **WHEN** `x` vale `[1,2]` ed e' dichiarato `int_a`, e il programma stampa `? (x is int_a)` e `? ([1,"a"] is int_a)`
- **THEN** stampa `true` e `false`, perche' `is` scende negli elementi come con `array[int]`

### Requirement: l'alias e' trasparente al tipo sottostante
L'alias SHALL comportarsi in ogni controllo come il tipo sottostante: `--typecheck` applica le
sue regole, il messaggio d'errore stampa il tipo sottostante, `is` ha la stessa semantica e il
valore letto stampa il tipo sottostante, non il nome dell'alias.

#### Scenario: due alias dello stesso tipo sono equivalenti
- **WHEN** il programma dichiara `type array[int] int_a` e `type array[int] int_b`, e `x` vale `[1,2]`
- **THEN** `(x is int_a)` e `(x is int_b)` valgono entrambi `true`

#### Scenario: stampa del valore del nome
- **WHEN** il programma esegue `type array[int] int_a` e `? int_a`
- **THEN** stampa `array[int]`, non `int_a`

### Requirement: il tipo dichiarato puo' essere qualunque forma di tipo
`<tipo>` SHALL accettare tutte le forme oggi accettate dal nonterminale `type`: i tipi di base
(anche `any`/`?`), un nome utente anche qualificato, `array[...]`, `dict[...]`, `tuple[...]`, i
tipi proc/func, un'unione di alternative e `T!` (o `T not`).

#### Scenario: tipi composti
- **WHEN** il programma esegue `type array[int|str] t`, `type tuple[int,str] coppia` e `type (int:str) f`, e stampa `? t`, `? coppia`, `? f`
- **THEN** stampa `array[int|str]`, `tuple[int,str]` e `(int:str)`

#### Scenario: tipo di base
- **WHEN** il programma esegue `type int numero` e `var numero n := 3`
- **THEN** `? n` stampa `3` e `? (n is numero)` stampa `true`

### Requirement: l'alias si usa qualificato tra moduli
Dopo `import q`, un alias dichiarato in `q` SHALL essere usabile come `q.<nome>` in ogni
posizione che accetta un tipo, senza che il nome venga copiato nel modulo importatore.

#### Scenario: tipo qualificato
- **WHEN** il modulo `q` dichiara `type array[int] int_a` e un altro modulo esegue `import q`, `var q.int_a x := [1,2]` e `? (x is q.int_a)`
- **THEN** stampa `[1,2]` e `true`

### Requirement: ambito e ordine della dichiarazione
`type` SHALL essere accettato solo al livello del modulo: nel corpo di una classe o di una
func/proc SHALL essere un errore di sintassi. La dichiarazione SHALL avere effetto quando viene
eseguita: usare l'alias prima di quella riga SHALL essere un errore a runtime.

#### Scenario: uso prima della dichiarazione
- **WHEN** il programma esegue `var int_a x := [1]` e solo dopo `type array[int] int_a`
- **THEN** l'esecuzione fallisce con un errore che nomina `int_a` (`name not found`)

#### Scenario: type dentro una funzione
- **WHEN** un `proc` contiene la riga `type int numero`
- **THEN** la compilazione fallisce con `syntax error` alla riga e il codice di uscita e' maggiore di zero

### Requirement: esecuzione del p-code TYPEDECL
Il p-code `TYPEDECL <nome>` SHALL consumare l'oggetto tipo in cima allo stack di esecuzione e
dichiarare `<nome>` nel contesto corrente senza tipo dichiarato. Un `.pcd` che contiene
`TYPEDECL` non SHALL terminare con l'errore `pcode not implemented`, e nel listing il p-code
SHALL apparire come `TYPEDECL <nome>`.

#### Scenario: esecuzione da p-code
- **WHEN** si esegue un `.pcd` con `INT_TYPE`, `ARRAY_TYPE`, `TYPEDECL int_a` seguito da una lettura di `int_a`
- **THEN** la lettura da' il tipo `array[int]` e l'esecuzione termina con codice 0

### Requirement: il nome alias e' raggiungibile dal garbage collector
L'oggetto tipo legato all'alias SHALL restare raggiungibile per il garbage collector finche'
il contesto del modulo e' vivo, compresi i tipi composti (elementi, alternative, parametri).

#### Scenario: tipo composto con --gc
- **WHEN** un programma dichiara `type array[tuple[int,str]] t`, lo usa e viene eseguito con `--gc`
- **THEN** l'output del programma e il tipo `t` restano corretti e il rapporto del GC non segnala errori

### Requirement: compatibilita' del p-code dei sorgenti senza type
Il p-code dei sorgenti che non contengono `type` SHALL restare byte per byte quello del
compilatore precedente.

#### Scenario: fixture esistenti
- **WHEN** si ricompilano le fixture di `test/`
- **THEN** i `.pcd` prodotti sono identici a quelli del compilatore precedente
