# zip-module Specification

## Purpose
Definisce il modulo nativo `zip`: leggere e scrivere archivi zip con il tipo `Zip` e i suoi stati, la ricerca veloce di
un file in un archivio grande, la lettura in memoria, il trattamento dei nomi pericolosi e dei dati rovinati, la
differenza fra gli errori del programma e quelli che dipendono dall'archivio o dal disco.

## Requirements

### Requirement: Il modulo zip e il tipo Zip

`import zip` SHALL dare il tipo `zip.Zip`, le funzioni `Open` e `Crc32` e le costanti `EXTRACT_FROM_ZIP`, `CREATE_NEW_ZIP`, `APPEND_TO_ZIP` e `CREATE_ZIP_AT_END`. `zip.Zip()` SHALL creare un archivio chiuso. Uno `Zip` non piu' raggiungibile SHALL essere chiuso, completando le scritture, quando il GC lo libera o alla fine del programma.

#### Scenario: appena creato
- **WHEN** il programma esegue `? zip.Zip()`
- **THEN** stampa `<Zip closed>`

#### Scenario: archivio dimenticato aperto
- **WHEN** un programma crea un archivio, vi aggiunge un file e finisce senza `Close`
- **THEN** l'archivio si apre e contiene il file

### Requirement: Aprire un archivio

`zip.Open(name, mode)` SHALL dare uno `Zip` aperto, o `nil` se non riesce; il metodo `Open` SHALL dare un `bool`, con il motivo in `Error`. Senza `mode` l'archivio SHALL aprirsi in lettura. Un modo sconosciuto e un `Open` su uno `Zip` aperto SHALL essere errori a runtime.

#### Scenario: archivio che manca
- **WHEN** il programma esegue `? zip.Open("manca.zip")`
- **THEN** stampa `nil`

#### Scenario: file che non e' un archivio
- **WHEN** `z.Open("testo.txt")` riguarda un file di testo
- **THEN** il risultato e' `false`, `z.Closed` e' `true` e `z.Error` non e' vuoto

#### Scenario: modo sconosciuto
- **WHEN** il programma esegue `zip.Open("a.zip", "q")`
- **THEN** l'errore e' `Open: invalid mode: q`

### Requirement: Gli stati di uno Zip

`Opened`, `Closed`, `Readable` e `Writable` SHALL leggersi come `bool`, usarsi in `state` e `switch state` ed essere tipi (`zip.Zip.Readable`). Un metodo chiamato nello stato sbagliato SHALL dare un errore a runtime che nomina il metodo.

#### Scenario: estrarre da un archivio chiuso
- **WHEN** il programma chiama `Extract()` su `zip.Zip()`
- **THEN** l'errore e' `Extract: the archive is not open for reading`

#### Scenario: aggiungere a un archivio in lettura
- **WHEN** `CompressFile("a.txt")` e' chiamato su un archivio aperto in lettura
- **THEN** l'errore e' `CompressFile: the archive is not open for writing`

### Requirement: L'indice si legge una volta sola

La ricerca di un nome SHALL leggere l'indice dell'archivio una volta sola per ogni apertura e SHALL NOT leggere il contenuto degli altri file. Le ricerche seguenti SHALL usare la tabella in memoria.

#### Scenario: un file fra centomila
- **WHEN** da un archivio di 500 MB con 100.000 file si estrae l'ultimo
- **THEN** i byte letti sono all'incirca quelli dell'indice piu' quelli del file estratto, qualunque sia la dimensione degli altri

### Requirement: Estrarre un file

`ExtractFile(name, save_as, touch, crc32)` SHALL estrarre la voce `name` in `save_as`, creando le cartelle che mancano; senza `save_as` SHALL usare la directory corrente e la sola ultima parte del nome. SHALL dare `false`, con il motivo in `Error`, se la voce manca o l'estrazione non riesce. Il parametro `crc32`, per riferimento, SHALL ricevere il CRC della voce.

#### Scenario: con una destinazione
- **WHEN** l'archivio contiene `a/b.txt` e il programma esegue `z.ExtractFile("a/b.txt", "nuova/c.txt")`
- **THEN** il risultato e' `true` e `nuova/c.txt` ha il contenuto della voce

#### Scenario: voce che manca
- **WHEN** il programma chiede una voce che non c'e'
- **THEN** il risultato e' `false` e nessun file e' creato

### Requirement: Estrarre l'archivio

`Extract(root, files, keep_relative_path, touch, unsafe)` SHALL estrarre in `root` tutte le voci, o quelle di `files`. SHALL dare `true` solo se tutte riescono; una che fallisce SHALL NOT fermare le altre. Con `keep_relative_path := false` ogni file SHALL finire direttamente in `root`.

#### Scenario: solo alcuni
- **WHEN** il programma esegue `z.Extract("out", ["a/b.txt", "manca"])`
- **THEN** `out/a/b.txt` c'e' e il risultato e' `false`

### Requirement: Nomi che escono dalla cartella

`Extract` SHALL saltare le voci il cui nome e' un percorso assoluto o contiene una parte `..`, estrarre le altre, dare `false` e nominare la prima in `Error`. Con `unsafe := true` SHALL estrarle attaccando il nome a `root`.

#### Scenario: di norma
- **WHEN** l'archivio contiene `a.txt` e `../fuori.txt` e il programma esegue `z.Extract("out")`
- **THEN** `out/a.txt` c'e', `fuori.txt` no, il risultato e' `false` e `z.Error` e' `unsafe name: ../fuori.txt`

#### Scenario: su richiesta
- **WHEN** il programma esegue `z.Extract("out", unsafe := true)`
- **THEN** `fuori.txt` e' accanto a `out` e il risultato e' `true`

### Requirement: Nomi pericolosi con una destinazione scelta

`ExtractFile` e `OpenFile` con `save_as` SHALL accettare qualunque nome di voce, e cosi' `z[...]`, `Has` e `Dir`, che non scrivono su disco.

#### Scenario: una voce con ..
- **WHEN** il programma esegue `z.ExtractFile("../fuori.txt", "qui.txt")`
- **THEN** il risultato e' `true` e `qui.txt` ha il contenuto della voce

### Requirement: Dati rovinati

Una voce il cui contenuto non corrisponde al CRC SHALL dare `false`. Il file di destinazione SHALL comparire solo a estrazione riuscita, e un file che c'era prima SHALL restare com'era.

#### Scenario: un byte cambiato
- **WHEN** un byte compresso della voce e' alterato e `ExtractFile` scrive su un file che esiste
- **THEN** il risultato e' `false`, `Error` non e' vuoto e il file ha il contenuto di prima

### Requirement: Leggere in memoria

`z[name]` SHALL dare un `file.MemFile` in lettura con il contenuto della voce, senza scrivere su disco. Una voce che manca o e' rovinata SHALL essere un errore a runtime. `Has(name)` SHALL dire se la voce c'e'.

#### Scenario: lettura diretta
- **WHEN** la voce `a.txt` contiene `ciao` e il programma esegue `? z["a.txt"].Read()`
- **THEN** stampa `ciao`

#### Scenario: voce che manca
- **WHEN** `z.Has("b.txt")` e' `false` e il programma legge `z["b.txt"]`
- **THEN** l'errore e' `zip: file 'b.txt' not found`

### Requirement: Scorrere un archivio

`for each f, nome in z` SHALL dare ogni file dell'archivio, nell'ordine in cui vi si trova, come `file.MemFile`, con il suo nome come chiave. Le voci che sono cartelle SHALL essere saltate.

#### Scenario: due file e una cartella
- **WHEN** l'archivio contiene `a.txt`, `d/` e `d/b.txt`
- **THEN** il ciclo fa due giri, con le chiavi `a.txt` e `d/b.txt`

### Requirement: Estrarre e aprire

`OpenFile(name, save_as, touch)` SHALL estrarre la voce come `ExtractFile` e dare il file aperto in lettura, o `nil` se non riesce.

#### Scenario: apertura
- **WHEN** il programma esegue `z.OpenFile("a.txt", "copia.txt")`
- **THEN** il risultato e' un `file.File` in lettura su `copia.txt`

### Requirement: Elenco e ricerca dei nomi

`Dir(files := true, dirs := false)` SHALL dare un `array[str]` con i nomi, nell'ordine dell'archivio; una cartella finisce con `/`. I nomi SHALL confrontarsi con le maiuscole; in un nome cercato `\` SHALL valere `/`. Fra due voci con lo stesso nome SHALL valere l'ultima.

#### Scenario: solo i file
- **WHEN** l'archivio contiene `a.txt`, `d/` e `d/b.txt`
- **THEN** `z.Dir()` e' `["a.txt", "d/b.txt"]` e `z.Dir(false, true)` e' `["d/"]`

### Requirement: Aggiungere un file

`CompressFile(name, store_as, compression_level := -1)` SHALL aggiungere un file, o una directory senza il suo contenuto, con il nome `store_as` o, senza, con la sola ultima parte di `name`. SHALL dare `false` se il file non si legge. Un livello fuori da -1..9 SHALL essere un errore a runtime.

#### Scenario: andata e ritorno
- **WHEN** il programma aggiunge `a.txt`, chiude, riapre in lettura ed estrae
- **THEN** il contenuto e la data di modifica (a meno di 2 secondi) sono quelli di partenza

### Requirement: Aggiungere una cartella

`Compress` SHALL aggiungere i file di `dir` che rispettano `filter`, con le sottocartelle se `recursive`, e quelli di `files`; `prefix_path` SHALL precedere ogni nome. L'archivio in scrittura SHALL NOT aggiungere se stesso. I nomi SHALL essere in ordine alfabetico.

#### Scenario: archivio dentro la cartella
- **WHEN** `d/z.zip` e' in scrittura e il programma esegue `z.Compress("d")`
- **THEN** l'archivio contiene gli altri file di `d` e non `z.zip`

### Requirement: Archivi grandi

Archivi e file oltre 4 GB, e archivi con piu' di 65.535 voci, SHALL leggersi e scriversi.

#### Scenario: molte voci
- **WHEN** il programma crea un archivio con 70.000 file e lo riapre
- **THEN** `z.Dir().Len` e' `70000`

### Requirement: Crc32 di un file

`zip.Crc32(name)` SHALL dare il CRC a 32 bit di un file su disco, da 0 a 4294967295, o `nil` se non si legge.

#### Scenario: valore noto
- **WHEN** `a.txt` contiene `abc`
- **THEN** `zip.Crc32("a.txt")` e' `891568578`

### Requirement: Uno Zip non si salva

`Save` SHALL rifiutare uno `Zip`, e la copia profonda di un contenitore SHALL condividerlo.

#### Scenario: Save
- **WHEN** il programma esegue `f.Save(z)`
- **THEN** l'errore comincia con `Save: cannot serialize`
