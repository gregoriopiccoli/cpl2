# file-module Specification

## Purpose
Definisce il modulo nativo `file`: il tipo `File` per leggere e scrivere file di testo a righe o per
intero, l'apertura che restituisce `nil` quando fallisce, e le funzioni `Exist` e `Size` sul file
system.

## Requirements

### Requirement: Il modulo file e il tipo File

Dopo `import file`, `file.File` SHALL essere un tipo: `file.File()` SHALL creare un file chiuso,
`var file.File f` SHALL dichiarare una variabile di quel tipo, `(f is file.File)` SHALL valere `true`
per un valore creato dal modulo, e con `--typecheck` un altro valore SHALL essere rifiutato. Un
`File` SHALL stampare `<File <nome> <modo>>` quando e' aperto e `<File closed>` quando e' chiuso.
Chiamare `file.File` con argomenti SHALL essere un errore a runtime.

#### Scenario: costruzione e tipo
- **WHEN** il programma esegue `import file`, `var file.File f := file.File()` e `? f, " ", (f is file.File)`
- **THEN** stampa `<File closed> true`

#### Scenario: tipo rifiutato
- **WHEN** con `--typecheck` il programma esegue `var file.File g := 3`
- **THEN** l'esecuzione fallisce con un errore di tipo

### Requirement: Aprire con il metodo Open

`f.Open(name, mode:="r")` SHALL aprire il file `name` nel modo indicato: `"r"` per leggere, `"w"`
per scrivere creando il file o svuotandolo, `"a"` per scrivere in fondo creandolo se manca. Un modo
diverso SHALL essere l'errore `Open: invalid mode: <modo>`. Un file che il sistema non apre SHALL
essere l'errore `Open: cannot open <nome>: <motivo>`. `Open` su un file gia' aperto SHALL essere
l'errore `Open: the file is already open`.

#### Scenario: file assente
- **WHEN** il programma esegue `f.Open("non_esiste.txt")`
- **THEN** l'esecuzione fallisce con un errore che inizia con `Open: cannot open non_esiste.txt: `

#### Scenario: modo non valido
- **WHEN** il programma esegue `f.Open("a.txt", "x")`
- **THEN** l'esecuzione fallisce con `Open: invalid mode: x`

### Requirement: Aprire con la funzione del modulo

`file.Open(name, mode:="r")` SHALL restituire un `File` aperto, o `nil` quando il sistema non apre il
file. Un modo non valido SHALL essere l'errore `Open: invalid mode: <modo>`, come per il metodo.

#### Scenario: apertura riuscita
- **WHEN** il programma esegue `var any g := file.Open("a.txt", "w")` e `? g`
- **THEN** stampa `<File a.txt w>`

#### Scenario: apertura fallita
- **WHEN** il programma esegue `? file.Open("non_esiste.txt")`
- **THEN** stampa `nil`

### Requirement: Scrivere

`f.Write(text := "", newline := true)` SHALL scrivere `text` seguito da `\n`, e senza `\n` se `newline` e' `false`; `f.WriteLine(s)` SHALL scrivere `s` seguita da `\n`. Il file SHALL essere aperto in `"w"` o `"a"`: su un file chiuso o aperto in lettura SHALL essere l'errore `<metodo>: the file is not open for writing`.

#### Scenario: scrittura e accodamento
- **WHEN** il programma apre `a.txt` in `"w"`, esegue `Write("uno")` e `Write("du", false)`, chiude, apre in `"a"`, esegue `Write("e")`, chiude, e poi legge tutto con `ReadAll()`
- **THEN** il testo letto e' `uno\ndue\n`

#### Scenario: scrittura su un file in lettura
- **WHEN** il programma apre un file esistente in `"r"` ed esegue `Write("x")`
- **THEN** l'esecuzione fallisce con `Write: the file is not open for writing`

### Requirement: Leggere a righe

`f.Read()` SHALL restituire la riga seguente senza il `\n` finale e senza un `\r` che lo precede.
L'ultima riga SHALL essere letta anche se non finisce con `\n`. `f.Eof()` SHALL valere `true` quando
non resta niente da leggere e `false` altrimenti, anche prima della prima `Read`. `Read` quando
`Eof()` e' `true` SHALL essere l'errore `Read: end of file`. `Read`, `ReadAll` ed `Eof` su un file
chiuso o aperto in scrittura SHALL essere l'errore `<metodo>: the file is not open for reading`.

#### Scenario: ciclo di lettura
- **WHEN** `a.txt` contiene `uno\r\ndue\ntre` e il programma esegue `while not f.Eof()` con `? f.Read()` nel corpo
- **THEN** stampa `uno`, `due` e `tre` su tre righe

#### Scenario: file vuoto
- **WHEN** il programma apre in lettura un file vuoto ed esegue `? f.Eof()`
- **THEN** stampa `true`

#### Scenario: oltre la fine
- **WHEN** dopo l'ultima riga il programma esegue `f.Read()`
- **THEN** l'esecuzione fallisce con `Read: end of file`

### Requirement: Leggere tutto

`f.ReadAll()` SHALL restituire tutto il testo dalla posizione corrente alla fine, senza
trasformazioni, e `""` quando non resta niente; dopo, `Eof()` SHALL valere `true`.

#### Scenario: dopo una riga
- **WHEN** `a.txt` contiene `uno\ndue\n` e il programma esegue `f.Read()` e poi `f.ReadAll()`
- **THEN** `ReadAll` restituisce `due\n`

### Requirement: Chiudere

`f.Close()` SHALL chiudere il file, scrivendo quanto resta; su un file chiuso SHALL NOT fare niente.
Dopo `Close`, `f.Open` SHALL poter riaprire lo stesso oggetto. Un `File` aperto che il programma non
raggiunge piu' SHALL essere chiuso quando il garbage collector lo raccoglie, e comunque alla fine del
programma, scrivendo quanto resta.

#### Scenario: doppia chiusura
- **WHEN** il programma esegue `f.Close()` due volte
- **THEN** non c'e' alcun errore

#### Scenario: file dimenticato aperto
- **WHEN** un programma apre `b.txt` in `"w"`, esegue `WriteLine("x")` e termina senza `Close`, e un secondo programma legge `b.txt`
- **THEN** il secondo programma legge `x`

### Requirement: Exist e Size

`file.Exist(name)` SHALL valere `true` se `name` e' un file regolare e `false` altrimenti (anche per
una directory). `file.Size(name)` SHALL restituire la dimensione in byte di un file regolare e `-1`
per un nome che non e' un file regolare; la dimensione e' un `int` a 64 bit, quindi non ha un limite
pratico.

#### Scenario: file esistente
- **WHEN** `a.txt` contiene `uno\n` e il programma esegue `? file.Exist("a.txt"), " ", file.Size("a.txt")`
- **THEN** stampa `true 4`

#### Scenario: nome assente e directory
- **WHEN** il programma esegue `? file.Exist("manca.txt"), " ", file.Size("manca.txt"), " ", file.Exist(".")`
- **THEN** stampa `false -1 false`

### Requirement: I nomi del modulo e del tipo

`file.Dict` SHALL contenere `File`, `MemFile`, `Pipe`, `Open`, `Exist`, `Size`, `Delete`, `Rename`, `ReadOnly`, `Path`, `Name`, `Ext`, `Time`, `SetTime` e `Touch`. Il `Dict` di un `File` SHALL contenere
i nomi dei suoi metodi, fra cui `Open`, `Close`, `Read`, `ReadAll`, `Write`, `WriteLine`, `Eof`.

#### Scenario: nomi
- **WHEN** il programma stampa ordinati `file.Dict` e `file.File().Dict`
- **THEN** compaiono i nomi elencati

### Requirement: Il tipo MemFile

Dopo `import file`, `file.MemFile` SHALL essere un tipo: `file.MemFile()` SHALL creare un file in
memoria vuoto, aperto in lettura e scrittura; chiamarlo con argomenti SHALL essere l'errore
`file.MemFile: the constructor takes no parameters`. Un `MemFile` SHALL stampare `<MemFile rw>`
quando e' aperto in lettura e scrittura, `<MemFile <nome> <modo>>` dopo `Open`, `<MemFile closed>`
quando e' chiuso.

#### Scenario: costruzione
- **WHEN** il programma esegue `import file` e `? file.MemFile()`
- **THEN** stampa `<MemFile rw>`

### Requirement: MemFile e' un sottotipo di File

Un valore `MemFile` SHALL appartenere al tipo `file.File`: SHALL poter essere passato a un parametro,
assegnato a una variabile o a un attributo di tipo `file.File` anche con `--typecheck`, `(m is
file.File)` SHALL valere `true` e un `case file.File` di `switch type` SHALL prenderlo. Un `File` SHALL
non appartenere al tipo `file.MemFile`.

#### Scenario: passato dove serve un File
- **WHEN** con `--typecheck` il programma dichiara `proc scrivi(file.File f)` con `f.WriteLine("x")`, chiama `scrivi(m)` con `m` un `MemFile` ed esegue `? m.Text()`
- **THEN** non c'e' errore di tipo e la stampa e' `x` seguita da un a capo

#### Scenario: non il contrario
- **WHEN** il programma esegue `? (file.File() is file.MemFile)`
- **THEN** stampa `false`

### Requirement: I metodi di File su un MemFile

Un `MemFile` SHALL avere i metodi di `File` (`Open`, `Close`, `Read`, `ReadAll`, `Write`,
`WriteLine`, `Eof`, `Save`, `Retrieve`) con gli stessi risultati e gli stessi messaggi di errore,
lavorando su un testo in memoria: la scrittura aggiunge in fondo, la lettura avanza da una posizione
che parte dall'inizio.

#### Scenario: scrivere e rileggere
- **WHEN** il programma esegue su un `MemFile` nuovo `m.WriteLine("uno")`, `m.Write("due")`, poi `? m.Read()`, `? m.Read()`, `? m.Eof()`
- **THEN** stampa `uno`, `due` e `true`

### Requirement: Open e Close su un MemFile

Su un `MemFile` `Open(name, mode)` SHALL comportarsi come su un file senza usare il file system:
`"w"` svuota il testo, `"a"` lo tiene e scrive in fondo, `"r"` riporta la lettura all'inizio; il
nome resta solo nella stampa. `Close` SHALL chiudere tenendo il testo. Gli errori di modo e di file
gia' aperto SHALL essere quelli di `File`.

#### Scenario: riaprire in lettura
- **WHEN** il programma scrive `"a"` con `WriteLine` su un `MemFile`, esegue `Close()`, `Open("x", "r")` e `? m.Read()`
- **THEN** stampa `a`

### Requirement: SetText e Text

`m.SetText(text)` SHALL sostituire il testo di un `MemFile` con `text`, aprirlo in lettura e
scrittura e riportare la lettura all'inizio. `m.Text()` SHALL restituire tutto il testo, in qualunque
stato del `MemFile`, anche chiuso.

#### Scenario: serializzare in una stringa
- **WHEN** il programma salva `[1, 2]` con `Save` su un `MemFile` `m`, poi esegue `m2.SetText(m.Text())` su un altro `MemFile` e `? m2.Retrieve()`
- **THEN** stampa `[1,2]`

### Requirement: Save e Retrieve di File

Un `File` SHALL avere i metodi `Save(value)`, `Retrieve(any fallback)`, `SaveTerm()` e `RetrieveTerm()`, che scrivono e leggono valori e fine di un gruppo
nel formato della capability `value-serialization`.

#### Scenario: giro su disco
- **WHEN** il programma salva `{"a": 1}` con `Save` su un `File` aperto in `"w"`, chiude, riapre in `"r"` ed esegue `? f.Retrieve()`
- **THEN** stampa `{a:1}`

### Requirement: SaveHeader

`f.SaveHeader(header := "Header", major := 1, minor := 0)` SHALL scrivere la riga `* --- <header> Vers. <major>.<minor>`. Un `header` con un a capo o un ritorno carrello,
o un numero negativo, SHALL essere un errore a runtime.

#### Scenario: la riga
- **WHEN** il programma esegue `m.SaveHeader("Magazzino", 2, 1)` su un `MemFile` vuoto
- **THEN** `m.Text()` e' `* --- Magazzino Vers. 2.1\n`

### Requirement: RetrieveHeader

`f.RetrieveHeader(header := "Header", major := 1, minor := 0, raiseerror := true)` SHALL leggere la riga corrente e restituire `true` quando e' un'intestazione con quel
nome e una versione non piu' nuova: `major` del file minore, oppure uguale con `minor` del file non maggiore. Altrimenti SHALL essere un errore, o `false` con `raiseerror`
uguale a `false`; la riga SHALL essere comunque letta.

#### Scenario: file di una versione precedente
- **WHEN** il file comincia con `* --- Magazzino Vers. 1.9` e il programma esegue `f.RetrieveHeader("Magazzino", 2, 1)`
- **THEN** ottiene `true` e la lettura e' alla riga seguente

#### Scenario: file piu' nuovo
- **WHEN** il file `d.txt` comincia con `* --- Magazzino Vers. 3.0` e il programma esegue `f.RetrieveHeader("Magazzino", 2, 1)`
- **THEN** l'esecuzione fallisce con `RetrieveHeader: d.txt:1: wrong major version: 3, expected at most 2`

#### Scenario: senza errore
- **WHEN** nello stesso caso il programma passa `raiseerror := false`
- **THEN** ottiene `false`

### Requirement: QueryHeader

`f.QueryHeader(@header, @major, @minor)` SHALL guardare la prima riga del file senza spostare la lettura; se e' un'intestazione SHALL mettere nome e numeri nelle variabili
passate, tutte facoltative, e restituire `true`, altrimenti SHALL restituire `false` senza modificarle.

#### Scenario: dopo qualche lettura
- **WHEN** il file ha l'intestazione `Magazzino` 2.1 e due valori, il programma legge intestazione e primo valore ed esegue `f.QueryHeader(@h, @ma, @mi)`
- **THEN** ottiene `true`, `h` e' `"Magazzino"`, `ma` e' `2`, `mi` e' `1`, e `Retrieve()` legge il secondo valore

#### Scenario: nessuna intestazione
- **WHEN** la prima riga del file e' `12`
- **THEN** `QueryHeader(@h)` da' `false` e `h` non cambia

### Requirement: Intestazioni con il BOM

`RetrieveHeader` e `QueryHeader` SHALL saltare un BOM UTF-8 all'inizio della riga, scritto dal vecchio cpl; `SaveHeader` SHALL non scriverlo.

#### Scenario: file del vecchio cpl
- **WHEN** il file comincia con il BOM seguito da `* --- Header Vers. 1.0`
- **THEN** `f.RetrieveHeader()` da' `true`

### Requirement: Gli stati di un File

Un `File` SHALL avere gli stati `Opened`, `Closed`, `Readable` e `Writable`, che si leggono come `bool` (`f.Opened`), si usano in `state` e `switch state` e non si possono assegnare.

#### Scenario: file aperto in lettura
- **WHEN** `f` e' stato aperto con il modo `"r"`
- **THEN** `f.Opened` e `f.Readable` sono `true`, `f.Closed` e `f.Writable` sono `false`

#### Scenario: file chiuso
- **WHEN** il programma esegue `f.Close()`
- **THEN** `f.Closed` e' `true` e gli altri sono `false`

#### Scenario: MemFile appena creato
- **WHEN** il programma crea `file.MemFile()`
- **THEN** `Opened`, `Readable` e `Writable` sono `true`

### Requirement: Gli stati di un File come tipi

`file.File.Opened`, `Closed`, `Readable` e `Writable` SHALL essere tipi. `Readable` e `Writable` SHALL essere sottotipi di `Opened`, e ognuno sottotipo di `file.File`; lo stesso vale per
`file.MemFile`, i cui stati sono sottotipi di quelli di `file.File`.

#### Scenario: parametro
- **WHEN** una proc ha il parametro `file.File.Readable! f` e riceve un file chiuso, con `--typecheck`
- **THEN** la chiamata da' un errore di tipo

#### Scenario: is
- **WHEN** `f` e' aperto in scrittura
- **THEN** `(f is file.File.Opened)` e' `true` e `(f is file.File.Readable)` e' `false`

### Requirement: Il tipo Pipe

`file.Pipe()` SHALL creare un canale chiuso, che solo `os.Exec` apre. SHALL avere gli stati `Opened`, `Closed`, `Readable` e `Writable`, anche come tipi. `Open()` SHALL dire se e' aperto. Un `Pipe` SHALL non essere un `file.File`.

#### Scenario: appena creato
- **WHEN** il programma esegue `var file.Pipe! p := file.Pipe()` e `? p.Open(), " ", p.Closed, " ", (p is file.File)`
- **THEN** stampa `false true false`

### Requirement: Leggere da un Pipe

`Read()`, `ReadAll()` ed `Eof()` di un `Pipe` in lettura SHALL valere come per un `File`, aspettando quello che manca; la fine SHALL arrivare quando nessun programma puo' piu' scriverci. Su un `Pipe` non in lettura SHALL essere errori a runtime.

#### Scenario: a righe
- **WHEN** il programma lanciato stampa `uno` e `due` e finisce, e cpl2 legge con `while not p.Eof()`
- **THEN** legge due righe, `uno` e `due`

#### Scenario: chiuso
- **WHEN** il programma esegue `(file.Pipe()).Read()`
- **THEN** l'errore a runtime e' `Read: the pipe is not open for reading`

### Requirement: Scrivere in un Pipe

`Write(data := "", newline := true)` SHALL scrivere il testo e andare a capo se `newline` e' `true`; `WriteLine(data)` SHALL andare a capo sempre. Se il programma lanciato non legge piu', SHALL essere un errore a runtime che si puo' prendere con `try`, senza terminare cpl2 per un segnale.

#### Scenario: programma gia' finito
- **WHEN** il programma lanciato e' finito e cpl2 esegue `p.Write("x")`
- **THEN** l'errore e' `Write: the program is no longer reading`

### Requirement: Un Pipe non si blocca a vicenda con gli altri

Mentre aspetta su un `Pipe`, cpl2 SHALL raccogliere quello che arriva dagli altri `Pipe` dello stesso `Exec`, cosi' che scrivere tutto l'input e poi leggere tutta l'uscita funzioni per qualunque dimensione.

#### Scenario: input e uscita grandi
- **WHEN** cpl2 lancia `cat` con `input := a` e `output := b`, scrive 100 MB in `a`, lo chiude e legge `b`
- **THEN** legge gli stessi 100 MB

### Requirement: Chiudere un Pipe

`Close()` SHALL chiudere il canale e su un `Pipe` chiuso non fare niente. Un `Pipe` non piu' raggiungibile SHALL chiudersi da solo. Chiudere quello in scrittura SHALL dire al programma lanciato che l'input e' finito.

#### Scenario: fine dell'input
- **WHEN** cpl2 lancia `wc -l` con `input := a` e `output := b`, scrive tre righe ed esegue `a.Close()`
- **THEN** `IntVal(b.Read())` e' `3`

### Requirement: Delete, Rename e ReadOnly di file

`file.Delete`, `file.Rename` e `file.ReadOnly` SHALL fare quello che fanno le funzioni con lo stesso nome del modulo `os`.

#### Scenario: cancellare
- **WHEN** `a.txt` c'e' e il programma esegue `? file.Delete("a.txt"), " ", file.Exist("a.txt")`
- **THEN** stampa `true false`

### Requirement: Path, Name ed Ext

`file.Path(name)` SHALL dare la cartella con la barra finale, o `""`, `file.Name(name)` il nome senza cartella ne' ultima estensione, `file.Ext(name)` l'ultima estensione con il punto, o `""`. Un nome che comincia con il solo punto SHALL non avere estensione. SHALL non guardare il disco.

#### Scenario: un percorso
- **WHEN** il programma esegue `? file.Path("a/b.tar.gz"), " ", file.Name("a/b.tar.gz"), " ", file.Ext("a/b.tar.gz")`
- **THEN** stampa `a/ b.tar .gz`

#### Scenario: nome che comincia con il punto
- **WHEN** il programma esegue `? file.Name(".profile"), " [", file.Ext(".profile"), "]"`
- **THEN** stampa `.profile []`

### Requirement: Time, SetTime e Touch

`file.Time(name, utc := false)` SHALL dare la data di modifica come `datetime`, o `nil` se il file manca. `file.SetTime(name, time, utc := false)` SHALL cambiarla e `file.Touch(name)` SHALL mettere quella di adesso, con un `bool`; nessuna delle due SHALL creare il file.

#### Scenario: andata e ritorno
- **WHEN** il programma esegue `file.SetTime("a.txt", #2026-03-01 10:20:30#)` e `? file.Time("a.txt")`
- **THEN** stampa `2026-03-01 10:20:30`

### Requirement: Next di File e Pipe

`Next()` di `File`, `MemFile` e `Pipe` SHALL fare quello che fa `Read()`: la prossima riga, un errore alla fine.

#### Scenario: una riga
- **WHEN** un `MemFile` contiene `a` e `b` su due righe e il programma chiama `Read()` e poi `Next()`
- **THEN** riceve `a` e poi `b`

#### Scenario: alla fine
- **WHEN** non ci sono altre righe e il programma chiama `Next()`
- **THEN** l'errore e' `Next: end of file`
