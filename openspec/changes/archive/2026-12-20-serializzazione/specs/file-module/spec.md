# file-module (delta)

## ADDED Requirements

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

Un `File` SHALL avere i metodi `Save(value)` e `Retrieve()`, che scrivono e leggono un valore nel
formato della capability `value-serialization`.

#### Scenario: giro su disco
- **WHEN** il programma salva `{"a": 1}` con `Save` su un `File` aperto in `"w"`, chiude, riapre in `"r"` ed esegue `? f.Retrieve()`
- **THEN** stampa `{a:1}`
