# block-scope Specification

## Purpose
Definisce i blocchi delle istruzioni (rami di `if` e `switch`, corpi dei cicli, di `try`, `catch` e
`finally`) come scope delle variabili dichiarate al loro interno: nomi nascosti nel compilatore,
ridichiarazione a ogni giro di un ciclo, errori di compilazione per lo shadowing, nessun costo a
runtime.

## Requirements

### Requirement: I blocchi sono scope delle variabili
Una `var` dichiarata in un blocco SHALL essere visibile dalla dichiarazione alla fine del blocco.
Sono blocchi: i rami di `if`/`elseif`/`else`, i corpi di `while`, `repeat`, `for`, `for each`, i
rami di `switch` (`case`, `else`), i corpi di `try`, `catch`, `finally`, il corpo di `begin`. La
condizione di `until` SHALL vedere le variabili del corpo del `repeat`.

#### Scenario: dichiarazione dopo il blocco
- **WHEN** un programma contiene `if true`, `var int x := 100`, `else`, `var int y := 200`, `end` e poi `var int x, y` e `? x, y`
- **THEN** il programma termina senza errori e stampa `nilnil`

#### Scenario: stesso nome in due rami
- **WHEN** il ramo `then` di un `if` dichiara `var int x := 1` e il ramo `else` dichiara `var str x := "a"`
- **THEN** la compilazione riesce e ogni ramo usa la propria `x`

#### Scenario: fuori dal blocco il nome non esiste
- **WHEN** un `if true` dichiara `var int z := 1` e dopo l'`end` il programma esegue `? z`
- **THEN** l'esecuzione fallisce con `z name not found`

#### Scenario: until vede il corpo
- **WHEN** un `repeat` dichiara `var int k := i` e termina con `until k >= 3`
- **THEN** il ciclo termina quando `k` vale 3

#### Scenario: begin
- **WHEN** un `begin` dichiara `var int w := 1` e dopo l'`end` il programma dichiara `var str w := "a"` e lo stampa
- **THEN** la compilazione riesce e viene stampato `a`

### Requirement: Dichiarare in un ciclo
Una variabile dichiarata nel corpo di un ciclo SHALL essere dichiarata di nuovo a ogni giro senza
`name already in context`, con il valore dell'inizializzazione, o `nil` senza inizializzazione.

#### Scenario: var in un while
- **WHEN** un `while i < 3` contiene `var int z := i * 10`, `? z` e `i := i + 1`
- **THEN** stampa `0`, `10`, `20`

#### Scenario: var senza valore a ogni giro
- **WHEN** il corpo di un `for i := 1 to 2` esegue `var int w`, `? w` e poi `w := i`
- **THEN** stampa `nil` due volte

### Requirement: Le variabili di blocco hanno nomi nascosti
Il compilatore SHALL dare a ogni variabile di blocco un nome nascosto unico nel sorgente, il nome
seguito da un punto e un numero (`x.1`), e compilarne letture e scritture con quel nome e la sua
posizione, come i locali (`LOAD_LOCAL`, `STORE_LOCAL`). Le dichiarazioni SHALL essere `BLOCK_VAR` e
`BLOCK_VAR_STORE` (pcode 140 e 141).

#### Scenario: p-code di una variabile di blocco
- **WHEN** una proc senza parametri contiene `if true`, `var int x := 1`, `? x`, `end`
- **THEN** `./cpl2-asm` mostra `BLOCK_VAR_STORE x.1` e `LOAD_LOCAL x.1 0`

#### Scenario: Dict non mostra i nomi nascosti
- **WHEN** un modulo esegue un `if true` con `var int x := 1` e poi `? thismodule.Dict`
- **THEN** l'elenco non contiene `x.1`

### Requirement: BLOCK_VAR e BLOCK_VAR_STORE ridichiarano
`BLOCK_VAR <nome>` e `BLOCK_VAR_STORE <nome>` SHALL comportarsi come `VAR` e `VAR_STORE` (tipo,
promozione int -> float, `--typecheck`), salvo che un nome gia' dichiarato nel contesto corrente
SHALL ricevere il nuovo tipo e il nuovo valore (`nil` per `BLOCK_VAR`) invece di fallire.

#### Scenario: ridichiarazione con promozione
- **WHEN** un ciclo di due giri esegue `var float f := 1` nel corpo e `? f`
- **THEN** stampa `1.0` due volte

### Requirement: Nomi usati da for, for each e referenze
Una variabile di blocco SHALL poter essere la variabile di un `for` o di un `for each` (anche in una
comprehension) e un argomento `@x`: i pcode che portano il nome (`FOR_TO`, `FOR_DOWNTO`, `FOR_NEXT`,
`FOREACH_VAR`, `FOREACH_KEY`, `LOADREF`) SHALL portare il nome nascosto.

#### Scenario: for su una variabile di blocco
- **WHEN** un `if true` dichiara `var int i` e poi esegue `for i := 1 to 3` con `? i` nel corpo
- **THEN** stampa `1`, `2`, `3`

#### Scenario: referenza a una variabile di blocco
- **WHEN** un `if true` dichiara `var int q := 0`, chiama `p(@q)` con `proc p(int@ r)` che esegue `r := 7`, e stampa `q`
- **THEN** stampa `7`

### Requirement: Nessuno shadowing in un blocco
Il compilatore SHALL rifiutare una variabile di blocco con il nome di una gia' dichiarata nello
stesso corpo (un blocco esterno aperto, il corpo della funzione, parametri compresi, o il livello del
modulo) con `name 'x' is already declared outside this block`, e due dichiarazioni dello stesso
nome nello stesso blocco con `name 'x' is already declared in this block`, contando l'errore.

#### Scenario: nome gia' dichiarato fuori
- **WHEN** un modulo dichiara `var int x := 1` e poi un `if true` dichiara `var int x := 2`
- **THEN** il compilatore stampa `<riga>:<colonna>: name 'x' is already declared outside this block` ed esce con 1

#### Scenario: doppia dichiarazione nel blocco
- **WHEN** un `while` dichiara due volte `var int z`
- **THEN** il compilatore stampa `name 'z' is already declared in this block` ed esce con 1

#### Scenario: nome del modulo dentro una func
- **WHEN** il modulo dichiara `var int x` e una func dichiara `var int x` dentro un `if`
- **THEN** la compilazione riesce e la func usa la propria `x`

### Requirement: Messaggi con il nome visibile
Un messaggio a runtime che cita una variabile di blocco SHALL mostrare il nome scritto nel sorgente,
senza il suffisso `.<numero>`.

#### Scenario: check di tipo
- **WHEN** con `--typecheck` un `if true` dichiara `var int x := 1` ed esegue `x := "a"`
- **THEN** l'errore e' `x: value a is not compatible with type int`

### Requirement: Nessun costo sulle letture e sulle scritture
Letture e scritture delle variabili, di blocco o no, SHALL usare gli stessi pcode di prima; il
p-code di un programma senza `var` nei blocchi SHALL restare identico, e l'`Ir` per chiamata di
`fib(22)` e di un ciclo di chiamate di metodo misurato con callgrind SHALL restare invariato.

#### Scenario: p-code invariato
- **WHEN** si compila un fixture che non dichiara variabili nei blocchi
- **THEN** il `.pcd` e' identico byte per byte a quello prodotto prima della change
