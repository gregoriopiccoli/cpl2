# pcode-format Specification

## Purpose

Definisce il formato del file `.pcd` per gli aspetti che non riguardano un singolo costrutto del
linguaggio: la riga d'intestazione con la versione del p-code, il comportamento di interprete e
`verify` davanti a un p-code di un'altra versione, e la forma dell'operando del pcode `CALL` con
il numero degli argomenti e i flag della chiamata.

## Requirements

### Requirement: L'intestazione dichiara la versione 0.0.2

Ogni `.pcd` prodotto dal compilatore SHALL iniziare con la riga `#cpl20.0.2`, cioè `#cpl2`
seguito dalla versione del p-code. Compilatore, interprete e `verify` SHALL usare la stessa
versione, `0.0.2`.

#### Scenario: compilazione di un sorgente
- **WHEN** si compila `fib.cpl` con `./compiler fib.cpl`
- **THEN** la prima riga di `fib.pcd` è `#cpl20.0.2`

#### Scenario: compilazione da stdin
- **WHEN** si esegue `./compiler < fib.cpl > fib.pcd`
- **THEN** la prima riga di `fib.pcd` è `#cpl20.0.2`

### Requirement: Un p-code di un'altra versione non si esegue

Un `.pcd` la cui intestazione inizia con `#cpl2` ma dichiara una versione diversa da `0.0.2`
SHALL essere rifiutato dall'interprete senza eseguire nulla: su stderr
`<file>: p-code version <v>, expected 0.0.2`, codice d'uscita 1 per il programma principale e
`import failed` per un modulo. Un file la cui prima riga non inizia con `#cpl2` SHALL continuare
a essere rifiutato come file che non e' p-code: per l'interprete `<file>: not a compiled cpl2 file`.

#### Scenario: programma compilato con la versione precedente
- **WHEN** `vecchio.pcd` inizia con `#cpl20.0.1` e l'utente esegue `./interpreter vecchio.pcd`
- **THEN** su stderr compare `vecchio.pcd: p-code version 0.0.1, expected 0.0.2`, non viene eseguito nulla e il codice d'uscita è 1

#### Scenario: modulo compilato con la versione precedente
- **WHEN** il programma `u` esegue `import q1`, `q1.pcd` inizia con `#cpl20.0.1` e l'utente esegue `./interpreter u` senza `--jit`
- **THEN** su stderr compaiono `q1.pcd: p-code version 0.0.1, expected 0.0.2` e `u:1: import failed: q1`, e il codice d'uscita è 1

### Requirement: verify rifiuta un p-code di un'altra versione

`verify` SHALL rifiutare un `.pcd` di una versione diversa da `0.0.2` scrivendo su stderr
`verify: <file>: p-code version <v>, expected 0.0.2` e uscendo con codice 2.

#### Scenario: verify su un p-code della versione precedente
- **WHEN** `vecchio.pcd` inizia con `#cpl20.0.1` e l'utente esegue `./verify vecchio.pcd`
- **THEN** su stderr compare `verify: vecchio.pcd: p-code version 0.0.1, expected 0.0.2` e il codice d'uscita è 2

#### Scenario: file che non è p-code
- **WHEN** l'utente esegue `./verify prog.cpl` su un sorgente
- **THEN** su stderr compare `verify: prog.cpl is not cpl2 p-code` e il codice d'uscita è 2, come oggi

### Requirement: L'operando di CALL è il numero degli argomenti seguito dai flag

L'operando del pcode `CALL` SHALL essere un intero non negativo `n`, il numero di elementi sulla
pila dopo il chiamato (valori e marcatori dei nomi), seguito facoltativamente da uno spazio e da
lettere di flag, in qualunque ordine, ciascuna al più una volta: `N` (parametri per nome o
referenze `@v`), `S` (spread `x!`), `V` (chiamata verificata: prevista dal formato, mai emessa dal
compilatore, eseguita come la stessa chiamata senza `V`), `P` (contesto puro, capability
`pure-functions`).

#### Scenario: flag V
- **WHEN** un `.pcd` contiene `CALL 1 V` al posto di `CALL 1` per la chiamata `f(3)`
- **THEN** il programma si carica ed esegue `f(3)` con gli stessi controlli e lo stesso risultato di `CALL 1`

#### Scenario: flag P
- **WHEN** si compila `assert f(3) = 1` e `assert p(1, b:=2)`
- **THEN** il p-code contiene `CALL 1 P` e `CALL 3 NP`

### Requirement: Il flag P non cambia la versione del p-code

L'aggiunta del flag `P` e del pcode `PURE` SHALL lasciare invariata la versione del p-code: un
`.pcd` 0.0.2 scritto prima non contiene né l'uno né l'altro e si esegue come prima.

#### Scenario: un p-code compilato prima
- **WHEN** si esegue senza ricompilare un `.pcd` 0.0.2 compilato prima del cambio con un `assert` che chiama una funzione non pura
- **THEN** il programma si esegue come prima, senza il controllo di purezza

### Requirement: Il compilatore emette i flag della chiamata

Il compilatore SHALL emettere `CALL <n>` per una chiamata solo posizionale, `CALL <n> N` con nomi
o referenze, `CALL <n> S` con lo spread e `CALL <n> NS` con entrambi. Regole, messaggi d'errore e
risultato di ogni chiamata SHALL restare quelli di prima del cambio.

#### Scenario: chiamata posizionale
- **WHEN** si compila `p(1, 2)`
- **THEN** il p-code contiene `CALL 2`, come prima del cambio

#### Scenario: chiamata con un parametro per nome
- **WHEN** si compila `p(1, b:=2)`
- **THEN** il p-code contiene `CALL 3 N` (un valore, il marcatore del nome e il suo valore)

#### Scenario: chiamata con una referenza
- **WHEN** si compila `p(@v)`
- **THEN** il p-code contiene `CALL 1 N`

#### Scenario: chiamata con spread
- **WHEN** si compila `p(a!)`
- **THEN** il p-code contiene `CALL 1 S`

#### Scenario: nomi e spread insieme
- **WHEN** si compila `p(a!, b:=2)`
- **THEN** il p-code contiene `CALL 3 NS` e l'esecuzione dà lo stesso risultato di prima del cambio

#### Scenario: costruttore tipizzato
- **WHEN** si compila `array[int](1, 2, 3)`
- **THEN** il p-code contiene `CALL 3`, come prima del cambio

### Requirement: Un operando di CALL malformato è un p-code con errori

Un operando di `CALL` che non inizia con un intero non negativo, che ha una lettera diversa da
`N`, `S`, `V`, `P`, una lettera ripetuta o altro testo dopo le lettere SHALL rendere il file un p-code
con errori: l'interprete SHALL scrivere `<file> has errors!` e non eseguire nulla, come per un
`INT_CONST` fuori dall'intervallo.

#### Scenario: lettera sconosciuta
- **WHEN** un `.pcd` contiene `CALL 2 X`
- **THEN** su stderr compare `<file> has errors!`, non viene eseguito nulla e il codice d'uscita è 1

#### Scenario: operando non numerico
- **WHEN** un `.pcd` contiene `CALL N`
- **THEN** su stderr compare `<file> has errors!` e non viene eseguito nulla

### Requirement: Nessun costo a runtime

Il nuovo formato SHALL essere analizzato una sola volta, al caricamento del p-code. Il numero di
istruzioni eseguite su `fib(22)` e su un ciclo di chiamate di metodi posizionali, misurato con
callgrind sullo stesso programma, SHALL restare quello di prima del cambio, salvo variazioni
dell'avvio.

#### Scenario: fib(22) invariato
- **WHEN** si misura con callgrind `fib(22)` prima e dopo il cambio
- **THEN** il numero di istruzioni per chiamata è lo stesso; la differenza totale è limitata all'avvio

### Requirement: I parametri valore non cambiano la versione del p-code
La forma dell'operando di `GENERIC_CLASS` e `GENERIC_FUNC` per un parametro valore
(change parametri-valore) SHALL lasciare invariata la versione del p-code: un `.pcd` 0.0.2 scritto
prima non la contiene e si esegue come prima. Un sorgente senza parametri valore SHALL produrre lo
stesso p-code, byte per byte, di prima della change.

#### Scenario: un p-code compilato prima
- **WHEN** si esegue senza ricompilare un `.pcd` 0.0.2 compilato prima della change con una classe generica e una func generica istanziate
- **THEN** il programma si esegue come prima, con la stessa uscita

#### Scenario: fixture invariate
- **WHEN** si compila ogni `.cpl` di `test/` con il compilatore di prima e con quello nuovo
- **THEN** i due `.pcd` di ogni sorgente sono identici, tranne quelli delle fixture nuove della change
