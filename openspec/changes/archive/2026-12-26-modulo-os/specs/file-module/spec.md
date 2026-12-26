## ADDED Requirements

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

`Write(data, line := true)` SHALL scrivere il testo e andare a capo se `line` e' `true`; `WriteLine(data)` SHALL andare a capo sempre. Se il programma lanciato non legge piu', SHALL essere un errore a runtime che si puo' prendere con `try`, senza terminare cpl2 per un segnale.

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

## MODIFIED Requirements

### Requirement: I nomi del modulo e del tipo

`file.Dict` SHALL contenere `File`, `MemFile`, `Pipe`, `Open`, `Exist`, `Size`, `Delete`, `Rename`, `ReadOnly`, `Path`, `Name`, `Ext`, `Time`, `SetTime` e `Touch`. Il `Dict` di un `File` SHALL contenere
i nomi dei suoi metodi, fra cui `Open`, `Close`, `Read`, `ReadAll`, `Write`, `WriteLine`, `Eof`.

#### Scenario: nomi
- **WHEN** il programma stampa ordinati `file.Dict` e `file.File().Dict`
- **THEN** compaiono i nomi elencati
