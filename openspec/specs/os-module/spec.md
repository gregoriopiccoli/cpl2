# os-module Specification

## Purpose
Definisce il modulo nativo `os`: operazioni su file e cartelle, programmi lanciati con `Exec` e attesi con `Wait`, il
loro ingresso e le loro uscite verso un `file.Pipe`, un file o un altro programma, le informazioni sul sistema, e come si
sa perche' un'operazione non e' riuscita.

## Requirements

### Requirement: Il modulo os

`import os` SHALL dare un modulo nativo con le funzioni `Exist`, `ReadOnly`, `Delete`, `Rename`, `Copy`, `Move`, `Dir`, `DirCount`, `IsDir`, `Cd`, `Md`, `Rd`, `Exec`, `Wait`, `SystemInfo`, `UserName`, `ProgramDataPath`, `Error` e le costanti `SLASH`, `NEW_LINE`, `PLATFORM_WIN`, `PLATFORM_UNIX`.

#### Scenario: un modulo dell'utente con lo stesso nome
- **WHEN** accanto al programma c'e' `os.pcd` e il programma esegue `import os`
- **THEN** ottiene il modulo nativo

### Requirement: Il motivo di un'operazione non riuscita

Quello che dipende dal sistema SHALL dare `false` o `nil`, senza fermare il programma. `os.Error()` SHALL dare il motivo dell'ultima operazione di `os`, e delle stesse funzioni di `file`, oppure `""` se e' riuscita.

#### Scenario: file che manca
- **WHEN** `manca.txt` non c'e' e il programma esegue `os.Delete("manca.txt")`
- **THEN** ottiene `false` e `os.Error()` contiene `manca.txt`

### Requirement: Exist, IsDir e ReadOnly

`os.Exist(name)` SHALL essere `true` per un file o una cartella che c'e', `os.IsDir(name)` solo per una cartella. `os.ReadOnly(name)` SHALL dire se il file e' di sola lettura, `os.ReadOnly(name, b)` SHALL cambiarlo e dire se e' riuscito; per un file che manca SHALL dare `nil`.

#### Scenario: cartella
- **WHEN** il programma esegue `? os.Exist("."), " ", os.IsDir("."), " ", os.IsDir("a.txt")` e `a.txt` e' un file
- **THEN** stampa `true true false`

#### Scenario: sola lettura
- **WHEN** il programma esegue `os.ReadOnly("a.txt", true)` e poi `os.ReadOnly("a.txt")`
- **THEN** il secondo risultato e' `true`

### Requirement: Delete e Rename

`os.Delete(name)` SHALL cancellare un file, e non una cartella. `os.Rename(oldname, newname)` SHALL cambiare nome a un file o a una cartella, sostituendo un file che ha gia' il nome nuovo.

#### Scenario: cartella
- **WHEN** `d` e' una cartella vuota e il programma esegue `os.Delete("d")`
- **THEN** ottiene `false` e la cartella resta

### Requirement: Copy

`os.Copy(f1, f2)` SHALL copiare un file con i suoi permessi. Se la copia non riesce, un file che c'era gia' con il nome `f2` SHALL restare com'era. Copiare un file su se stesso SHALL lasciarne il contenuto e mettere la data di adesso.

#### Scenario: disco pieno
- **WHEN** `b.txt` c'e' e la copia di `a.txt` su `b.txt` si interrompe perche' il disco e' pieno
- **THEN** il risultato e' `false`, `b.txt` ha il contenuto di prima e non restano file provvisori

### Requirement: Move

`os.Move(f1, f2)` SHALL spostare un file, anche da un disco a un altro. Il file di partenza SHALL sparire solo quando quello nuovo e' completo.

#### Scenario: altro disco
- **WHEN** il programma sposta `a.txt` su un altro disco
- **THEN** il risultato e' `true`, il file nuovo ha lo stesso contenuto e `a.txt` non c'e' piu'

### Requirement: Dir

`os.Dir(name, files, dirs, split)` SHALL dare i nomi che passano il filtro in fondo a `name`, senza la cartella, in ordine alfabetico, con `*`, `?` e `*.*` per tutto. Con `split := true` SHALL dare un dict con le liste `files` e `dirs`. Per una cartella che non si legge SHALL dare `nil`.

#### Scenario: filtro
- **WHEN** `doc` contiene `b.txt`, `a.txt` e `c.md` e il programma esegue `? os.Dir("doc/*.txt")`
- **THEN** stampa `[a.txt,b.txt]`

#### Scenario: cartella che manca
- **WHEN** il programma esegue `os.Dir("manca/*")`
- **THEN** ottiene `nil`

### Requirement: DirCount

`os.DirCount(name, files, dirs, split, recursive)` SHALL contare come `Dir`. Con `recursive := true` SHALL entrare in tutte le sottocartelle, anche quelle il cui nome non passa il filtro, senza seguire i collegamenti; il filtro SHALL decidere solo che cosa si conta.

#### Scenario: ricorsivo
- **WHEN** `doc` contiene `a.txt` e `sub/b.txt` e il programma esegue `os.DirCount("doc/*.txt", recursive := true)`
- **THEN** ottiene `2`

### Requirement: Md e Rd

`os.Md(dir)` SHALL creare una cartella. `os.Rd(dir)` SHALL togliere una cartella vuota, e SHALL dare `false` lasciando tutto com'e' se non e' vuota.

#### Scenario: cartella con dei file
- **WHEN** `d` contiene un file e il programma esegue `os.Rd("d")`
- **THEN** ottiene `false` e il file c'e' ancora

### Requirement: Cd

`os.Cd()` SHALL dare la cartella corrente e `os.Cd(dir)` cambiarla, con un `bool`. Dopo il cambio, `import`, `Retrieve`, `--jit` e `param.WorkingPath()` SHALL trovare le stesse cose di prima.

#### Scenario: import dopo Cd
- **WHEN** il programma, lanciato con un percorso relativo, esegue `os.Cd("/")` e poi `import q`, con `q.pcd` accanto al programma
- **THEN** il modulo si carica

### Requirement: Exec

`os.Exec(cmd, wait := true)` SHALL dare il codice di uscita del programma, e senza `wait` il numero del processo, subito. Un `cmd` di tipo `str` SHALL passare dalla shell del sistema. SHALL dare `nil` se il programma non parte o e' interrotto da un segnale. `dir` SHALL essere la cartella corrente del programma lanciato.

#### Scenario: codice di uscita
- **WHEN** il programma esegue `? os.Exec("exit 3", wait := true)`
- **THEN** stampa `3`

### Requirement: Exec con una lista

Se `cmd` e' un `array[str]`, il primo elemento SHALL essere il programma e gli altri i suoi argomenti, passati come sono, senza shell. Una lista vuota SHALL essere un errore a runtime.

#### Scenario: argomento con caratteri speciali
- **WHEN** il programma esegue `os.Exec(["echo", "a; b *"], wait := true)`
- **THEN** si stampa `a; b *`

#### Scenario: programma che manca
- **WHEN** il programma esegue `os.Exec(["manca-davvero"], wait := true)`
- **THEN** ottiene `nil` e `os.Error()` contiene `manca-davvero`

### Requirement: Exec con un Pipe

Un `file.Pipe` chiuso passato a `output` o `error` SHALL diventare leggibile, uno passato a `input` scrivibile. Con `wait := true` l'uscita SHALL raccogliersi in memoria e leggersi dopo; un `Pipe` nuovo passato a `input` SHALL essere un errore a runtime.

#### Scenario: leggere l'uscita
- **WHEN** il programma esegue `os.Exec("echo ciao", wait := true, output := p)` e poi `? p.Read()`
- **THEN** stampa `ciao`

#### Scenario: uscita piu' grande del canale
- **WHEN** il programma lanciato stampa 10 MB, con `wait := true` e `output := p`
- **THEN** `Exec` finisce e `p.ReadAll().Len` e' 10485760

### Requirement: Exec con un File

Un `file.File` aperto in lettura SHALL poter essere l'`input`, e uno in scrittura l'`output` o l'`error`: il programma lanciato SHALL usarlo direttamente dal punto in cui era arrivato. Un `File` nel modo sbagliato e un `MemFile` SHALL essere errori a runtime.

#### Scenario: uscita su file
- **WHEN** il programma scrive `uno` in `f` con `WriteLine`, poi esegue `os.Exec("echo due", wait := true, output := f)` e chiude `f`
- **THEN** il file contiene le righe `uno` e `due`

### Requirement: Catene di programmi

Un `Pipe` in lettura SHALL poter essere l'`input` di un altro `Exec`, che SHALL riceverne tutto quello che non e' ancora stato letto. Il `Pipe` SHALL diventare chiuso.

#### Scenario: due programmi
- **WHEN** il programma esegue `os.Exec(["printf", "b\\na\\n"], output := p)` e poi `os.Exec("sort", wait := true, input := p, output := q)`
- **THEN** `q.Read()` e' `a` e `p.Closed` e' `true`

#### Scenario: Pipe letto in parte
- **WHEN** il programma ha gia' letto la prima riga di `p`, che ne ha tre, ed esegue `os.Exec("cat", wait := true, input := p, output := q)`
- **THEN** `q.ReadAll()` contiene la seconda e la terza riga

### Requirement: Wait

`os.Wait(pid, timeout)` SHALL aspettare un processo lanciato da `os.Exec` e dare il suo codice di uscita. SHALL dare `nil` se passano `timeout` millisecondi, se il codice e' gia' stato dato o se `pid` non e' un processo lanciato da `Exec`.

#### Scenario: codice
- **WHEN** il programma esegue `var int pid := os.Exec("exit 4")` e `? os.Wait(pid)`
- **THEN** stampa `4`

#### Scenario: tempo scaduto
- **WHEN** il processo dura dieci secondi e il programma esegue `os.Wait(pid, 50)`
- **THEN** ottiene `nil` subito dopo 50 millisecondi, e un altro `Wait` puo' ancora aspettarlo

### Requirement: Che cosa eredita un programma lanciato

Un programma lanciato con `Exec` SHALL ricevere da cpl2 solo input, output ed errore, e nessun altro file, archivio o connessione aperti. Quello che cpl2 ha stampato prima di `Exec` SHALL comparire prima dell'uscita del programma lanciato.

#### Scenario: file aperti
- **WHEN** cpl2 ha un `File` e un `Socket` aperti e lancia un programma
- **THEN** il programma lanciato vede aperti solo i file 0, 1 e 2

### Requirement: Informazioni sul sistema

`os.SystemInfo()` SHALL dare un dict con `platform` (uguale a `os.PLATFORM_WIN` o `os.PLATFORM_UNIX`), `name` e `version`. `os.UserName()` SHALL dare il nome dell'utente o `nil`. `os.ProgramDataPath()` SHALL essere `""` fuori da Windows.

#### Scenario: su Linux
- **WHEN** il programma esegue `? os.SystemInfo()["platform"] = os.PLATFORM_UNIX, " ", os.SLASH`
- **THEN** stampa `true /`

### Requirement: IsLink

`os.IsLink(name)` SHALL dare `true` se `name` e' un collegamento simbolico, anche quando quello che indica non c'e', e `false` in ogni altro caso.

#### Scenario: collegamento a una cartella
- **WHEN** `legame` e' un collegamento alla cartella `vera`
- **THEN** `os.IsLink("legame")` e `os.IsDir("legame")` danno `true`, e `os.IsLink("vera")` da' `false`

### Requirement: os.Error di ogni thread
`os.Error()` SHALL dare il motivo dell'ultima operazione del thread che la chiama.

#### Scenario: due thread
- **WHEN** un thread fallisce `os.Delete("manca")` e, prima che chiami `os.Error()`, un altro riesce in una copia
- **THEN** il primo riceve il motivo della sua `Delete`

### Requirement: Le pipe di un programma in thread diversi
Le pipe di uno stesso `Exec` SHALL poter essere usate da thread diversi, uno che scrive e uno che legge, senza bloccarsi qualunque sia la quantita' di dati.

#### Scenario: scrivere e leggere insieme
- **WHEN** un thread scrive 10 MB a `cat` e un altro ne legge l'uscita
- **THEN** il secondo riceve 10 MB uguali e tutti e due finiscono
