# pcode-format Specification

## Purpose

Definisce il formato del file `.pcd` per gli aspetti che non riguardano un singolo costrutto del
linguaggio: la riga d'intestazione con la versione del p-code, il comportamento di interprete e
`verify` davanti a un p-code di un'altra versione, e la forma dell'operando del pcode `CALL` con
il numero degli argomenti e i flag della chiamata.

## Requirements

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

### Requirement: L'intestazione dichiara la versione corrente
Ogni `.pcd` prodotto dal compilatore SHALL iniziare con la riga `#cpl20.0.5`. Compilatore,
interprete, `verify` e `--jit` SHALL prendere la versione corrente da `PCODE_VERSIONE`.

#### Scenario: compilazione di un sorgente
- **WHEN** si compila `fib.cpl` con `./cpl2-comp fib.cpl`
- **THEN** la prima riga di `fib.pcd` e' `#cpl20.0.5`

### Requirement: L'interprete esegue le versioni precedenti
L'interprete SHALL eseguire un `.pcd` `0.0.5`, `0.0.4`, `0.0.3` o `0.0.2` (tranne quelli con un import puntato), senza ricompilare e senza
`--jit`, con il comportamento con cui e' stato compilato: in un `0.0.2` `CONST` e `STORE_INIT` di un
attributo costante SHALL essere tradotti a load time nelle forme superficiali, che non congelano il
valore.

#### Scenario: un programma 0.0.2 con un const modificato
- **WHEN** `test/pcd_vecchi/const_0_0_2.pcd`, compilato prima della change da un sorgente che esegue `const array[int] a := [1,2]`, `a[0] := 9`, `? a`, viene eseguito con `./cpl2`
- **THEN** stampa `[9,2]` come quando e' stato compilato

#### Scenario: un modulo 0.0.2 importato da un programma 0.0.3
- **WHEN** il programma `0.0.5` `u` esegue `import q1` e `q1.pcd` e' `0.0.2`
- **THEN** `q1` si carica e le sue costanti restano superficiali, quelle di `u` sono profonde

### Requirement: Le altre versioni si rifiutano
Ogni versione diversa da `0.0.2`, `0.0.3`, `0.0.4` e `0.0.5` con l'intestazione `#cpl2` SHALL essere rifiutata
dall'interprete senza eseguire nulla: `<file>: p-code version <v>, expected 0.0.5`, codice 1
(`import failed` per un modulo). Un file che non inizia con `#cpl2` SHALL restare `<file>: not a
compiled cpl2 file`.

#### Scenario: la versione 0.0.1
- **WHEN** `vecchio.pcd` inizia con `#cpl20.0.1` e l'utente esegue `./cpl2 vecchio.pcd`
- **THEN** su stderr compare `vecchio.pcd: p-code version 0.0.1, expected 0.0.5` e il codice d'uscita e' 1

### Requirement: verify accetta le versioni precedenti
`verify` SHALL verificare un `.pcd` `0.0.2`, `0.0.3`, `0.0.4` o `0.0.5` e SHALL rifiutare ogni altra versione con
`verify: <file>: p-code version <v>, expected 0.0.5`, codice 2. Un file che non e' p-code resta
`verify: <file> is not cpl2 p-code`.

#### Scenario: verify su un p-code 0.0.2
- **WHEN** l'utente esegue `./cpl2-verify` su un `.pcd` `0.0.2`
- **THEN** la verifica gira come su un `0.0.5`

#### Scenario: verify sulla versione 0.0.1
- **WHEN** `vecchio.pcd` inizia con `#cpl20.0.1` e l'utente esegue `./cpl2-verify vecchio.pcd`
- **THEN** su stderr compare `verify: vecchio.pcd: p-code version 0.0.1, expected 0.0.5` e il codice d'uscita e' 2

### Requirement: Write dei file e dei socket nel p-code di prima
In un `.pcd` `0.0.2` o `0.0.3` il metodo `Write` di `file.File`, `file.MemFile` e `socket.Socket` SHALL avere il solo parametro `text`, obbligatorio, e SHALL scrivere senza andare a capo. `verify` SHALL controllare le sue chiamate con quella firma.

#### Scenario: un programma 0.0.3 che scrive in un file
- **WHEN** `test/pcd_vecchi/write_0_0_3.pcd`, compilato prima della change, viene eseguito con `./cpl2`
- **THEN** `m.Write("uno ")`, `m.Write(text := "due ")` scrivono `uno due ` su una riga sola, come quando e' stato compilato

#### Scenario: modulo 0.0.3 e programma 0.0.4
- **WHEN** un programma `0.0.4` importa un modulo `0.0.3` e tutti e due chiamano `Write("a")` sullo stesso file
- **THEN** solo quello del programma va a capo

### Requirement: Il segno CHECK davanti ai contratti
Il compilatore SHALL emettere `CHECK` prima di ogni pezzo di contratto e di ogni salvataggio di `old`, senza cambiare la versione del p-code. L'interprete SHALL toglierlo al caricamento, con tutto il pezzo quando i contratti non si controllano. `CHECK` SHALL NOT contare nelle impronte delle domande e delle librerie native, e `verify` SHALL ignorarlo.

#### Scenario: nessun costo
- **WHEN** si esegue senza opzioni una func con un `pre` e un `post`
- **THEN** le sue chiamate eseguono gli stessi pcode della func senza contratti

#### Scenario: libreria di prima
- **WHEN** si ricompila solo il `.pcd` di un modulo con func `native auto` che hanno contratti
- **THEN** la libreria costruita prima si usa ancora

### Requirement: Gli import puntati di prima si ricompilano

Un `.pcd` fino alla `0.0.4` con un `import` di un nome puntato SHALL essere rifiutato, dall'interprete e da `verify`, con `<file>: compiled when
'import a.b' defined 'b' instead of 'a.b': recompile the source`. Con `--jit` e il sorgente accanto SHALL essere ricompilato. `from a.b import x`
SHALL restare valido.

#### Scenario: senza --jit
- **WHEN** un `.pcd` `0.0.4` contiene `import a.b` e si esegue
- **THEN** non si esegue niente, il messaggio e' quello e il codice d'uscita e' 1

#### Scenario: con --jit
- **WHEN** lo stesso file ha il suo `.cpl` accanto e si esegue con `--jit`
- **THEN** si ricompila e gira
