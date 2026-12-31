# File, cartelle e programmi in cpl2: il modulo `os`

Con `import os` un programma cpl2 lavora con quello che sta fuori: copia e cancella file, guarda nelle cartelle, lancia altri programmi e ci parla. Per
parlare con un programma lanciato c'è il tipo `file.Pipe`, un canale, che sta nel modulo `file`.

I nomi delle funzioni sono quelli del vecchio cpl. La descrizione breve di ognuna è in `nativi/os.cpl` e `nativi/file.cpl`.

Ogni blocco `cpl2` è un programma intero e il blocco `output` che lo segue è quello che stampa con `./cpl2 -c` su Linux. Gli esempi creano file
nella cartella corrente: conviene provarli in una cartella vuota.

## Indice

1. Quando qualcosa non riesce
2. I file
3. Le cartelle
4. Nomi e date
5. Lanciare un programma
6. Leggere quello che stampa
7. Scrivergli
8. Mettere in fila più programmi
9. Usare un file
10. Aspettare
11. Gli stati e `verify`
12. Tutte le operazioni
13. Differenze dal vecchio cpl
14. Cosa non c'è ancora

---

## 1. Quando qualcosa non riesce

Un file può mancare, un disco può essere pieno, un programma può non esserci. Niente di questo ferma il programma: la funzione dà `false`, o `nil` se
doveva dare un valore, e `os.Error()` dice perché.

```cpl2
import os

if not os.Delete("manca.txt")
  ? os.Error()
end
? os.Exist("."), " [", os.Error(), "]"
```

```output
manca.txt: No such file or directory
true []
```

`os.Error()` parla dell'**ultima** operazione: `""` vuol dire che è riuscita. Vale anche per le funzioni di `file` della sezione 4.

Un uso sbagliato invece è un errore a runtime, come leggere da un canale chiuso.

## 2. I file

```cpl2
import os
import file

var file.File! f := file.File()
f.Open("conti.txt", "w")
f.WriteLine("dodici")
f.Close()

? os.Copy("conti.txt", "copia.txt")
? os.Move("copia.txt", "vecchi.txt"), " ", os.Exist("copia.txt")
? os.Rename("vecchi.txt", "conti.bak")
? os.ReadOnly("conti.bak", true), " ", os.ReadOnly("conti.bak")
? os.Copy("conti.txt", "conti.bak"), " ", os.Error()
? os.Delete("conti.bak"), " ", os.Dir("conti*")
```

```output
true
true false
true
true true
false conti.bak: Permission denied
true [conti.txt]
```

- **`Copy`** copia anche i permessi. Se non riesce, per esempio perché il disco è pieno, il file che c'era già con quel nome resta com'era.
- **`Move`** sposta anche su un altro disco; il file di partenza sparisce solo quando quello nuovo è completo.
- **`Rename`** vale anche per una cartella. `Rename`, `Copy` e `Move` sostituiscono senza chiedere un file che ha già il nome nuovo.
- **`Delete`** cancella file, non cartelle.
- La destinazione è sempre un nome di file: `os.Copy("a.txt", "doc")` non copia dentro la cartella `doc`, dà `false`.
- `os.Exist` è `true` anche per una cartella; `file.Exist` solo per un file.

## 3. Le cartelle

```cpl2
import os
import file

proc crea(str! nome)
  var file.File! f := file.File()
  f.Open(nome, "w")
  f.Close()
end

os.Md("doc")
os.Md("doc/img")
crea("doc/b.txt")
crea("doc/a.txt")
crea("doc/note.md")
crea("doc/img/c.txt")

? os.Dir("doc/")
? os.Dir("doc/*.txt")
? os.Dir("doc/", dirs := false)
? os.Dir("doc/", split := true)["dirs"]
? os.DirCount("doc/*.txt", recursive := true)
? os.Dir("manca/"), " ", os.Error()
? os.Rd("doc"), " ", os.IsDir("doc")
```

```output
[a.txt,b.txt,img,note.md]
[a.txt,b.txt]
[a.txt,b.txt,note.md]
[img]
3
nil manca/: No such file or directory
false true
```

Il nome passato a `Dir` è la cartella seguita da un filtro. Nel filtro `*` vale qualunque testo e `?` un carattere; `*.*`, o niente dopo la barra, vuol
dire tutto. **La barra conta**: `os.Dir("doc/")` è il contenuto di `doc`, `os.Dir("doc")` cerca qui un nome uguale a `doc`.

`Dir` dà solo i nomi, senza la cartella, in ordine alfabetico. `DirCount` conta senza costruire la lista; con `recursive := true` entra in tutte le
sottocartelle, e il filtro dice solo che cosa contare. I collegamenti a cartelle non si seguono.

`Md` crea una cartella sola, `Rd` ne toglie una vuota.

`os.Cd()` dà la cartella corrente, con la barra in fondo, e `os.Cd("doc")` la cambia: da lì partono i nomi relativi dei file. Gli `import` che vengono dopo
trovano i moduli dove li trovavano prima.

## 4. Nomi e date

Queste funzioni stanno nel modulo `file`.

```cpl2
import os
import file

var str! n := "doc/estate.2026.txt"
? file.Path(n), " | ", file.Name(n), " | ", file.Ext(n)
? file.Path(n) + file.Name(n) + ".bak"

var file.File! f := file.File()
f.Open("a.txt", "w")
f.Close()
file.SetTime("a.txt", #2026-07-01 10:30#)
? file.Time("a.txt")
file.Touch("a.txt")                          -- la data di adesso
? file.Time("a.txt") > #2026-07-01#, " ", file.Time("manca.txt")
```

```output
doc/ | estate.2026 | .txt
doc/estate.2026.bak
2026-07-01 10:30:00
true nil
```

`Path`, `Name` ed `Ext` guardano solo il testo, e messi in fila ridanno il nome. `Time` dà un `datetime` nell'ora locale, `file.Time(n, true)` in quella di
Greenwich; `nil` se il file manca, e un confronto con `nil` è un errore: se il file può mancare, controlla prima.

`file.Delete`, `file.Rename` e `file.ReadOnly` sono le stesse di `os`.

## 5. Lanciare un programma

```cpl2
import os

var int r := os.Exec("echo ciao; exit 3", wait := true)
? r

r := os.Exec(["echo", "un nome; con * dentro"], wait := true)
? r

? os.Exec(["programma-che-manca"], wait := true), " ", os.Error()
```

```output
ciao
3
un nome; con * dentro
0
nil programma-che-manca: No such file or directory
```

Ci sono due modi di dire che cosa lanciare:

- **un testo** va alla shell del sistema, come se fosse scritto sul terminale: `|`, `>`, `*`, `$HOME` funzionano;
- **un array** è il programma seguito dai suoi argomenti, che arrivano come sono. Non c'è la shell in mezzo: un programma da avviare in meno.

**Se un pezzo del comando arriva da fuori** (un nome di file, quello che ha scritto un utente) **usa l'array.** Nel testo un nome come `a; rm x` diventa un
altro comando; nell'array resta un nome.

Con `wait := true` `Exec` aspetta e dà il codice di uscita, di solito `0` se è andato bene. Senza, dà subito il numero del processo e il programma
continua: vedi la sezione 10. È `nil` se il programma non parte, o se l'ha interrotto un segnale. Un comando sbagliato passato alla shell dà invece `127`,
perché la shell è partita.

`dir := "cartella"` è la cartella corrente del programma lanciato; quella di cpl2 non cambia.

## 6. Leggere quello che stampa

Si passa a `output` un `file.Pipe` nuovo: `Exec` lo apre in lettura.

```cpl2
import os
import file

var file.Pipe! p := file.Pipe()
if os.Exec(["printf", "uno\ndue\ntre\n"], wait := true, output := p) = 0
  ? "la prima: ", p.Read()
  while not p.Eof()
    ? p.Read()
  end
end
p.Close()

var file.Pipe! errori := file.Pipe()
os.Exec("echo bene; echo male >&2", wait := true, output := p, error := errori)
? p.ReadAll().Trim(), " / ", errori.ReadAll().Trim()
```

```output
la prima: uno
due
tre
bene / male
```

Un `Pipe` si legge come un `File`: `Read` una riga, `ReadAll` tutto quello che resta, `Eof` per sapere se è finito. Passando lo stesso `Pipe` a `output` e
a `error` le due uscite si mescolano nell'ordine in cui arrivano.

Con `wait := true` l'uscita si raccoglie in memoria, grande quanto serve, e si legge dopo. Per un'uscita enorme togli `wait`: si legge mentre il programma
lavora, e in memoria ne resta poca.

**Per usare di nuovo un `Pipe` bisogna chiuderlo**, anche se è stato letto tutto. Uno dimenticato si chiude da solo.

## 7. Scrivergli

Un `Pipe` nuovo passato a `input` si apre in scrittura:

```cpl2
import os
import file

var file.Pipe! a := file.Pipe(), b := file.Pipe()
if os.Exec("sort", input := a, output := b) <> nil
  a.Write("pere")
  a.Write("mele")
  a.Write("fichi")
  a.Close()                                  -- l'input è finito
  ? b.ReadAll()
  b.Close()
end
```

```output
fichi
mele
pere

```

- **`Write` va a capo**, come quello di un `File`; `Write(testo, false)` no.
- **`Close` dice al programma che l'input è finito.** Senza, `sort` aspetterebbe altre righe, e `b.ReadAll()` aspetterebbe `sort`.
- Si può scrivere tutto e poi leggere tutto, qualunque sia la quantità: mentre aspetta su un canale, cpl2 legge e tiene da parte quello che arriva dagli altri
  dello stesso programma.
- Se il programma ha già smesso di leggere, `Write` dà l'errore `Write: the program is no longer reading`.
- Con un `Pipe` nuovo in `input` non si può usare `wait := true`: nessuno potrebbe scriverci. È un errore.

## 8. Mettere in fila più programmi

L'uscita di un programma può essere l'input del successivo. I dati vanno dall'uno all'altro senza passare da cpl2:

```cpl2
import os
import file

var file.Pipe! p := file.Pipe(), q := file.Pipe()
os.Exec(["printf", "b\na\nb\n"], output := p)
os.Exec(["sort", "-u"], wait := true, input := p, output := q)
? p
? q.Read(), q.Read()
```

```output
<Pipe closed>
ab
```

`p` è passato al secondo programma, quindi per cpl2 è chiuso. Se una parte era già stata letta, il secondo programma riceve il resto.

## 9. Usare un file

A `input`, `output` ed `error` si può passare anche un `file.File` aperto nel modo giusto. Il programma lo usa direttamente, da dove era arrivato:

```cpl2
import os
import file

var file.File! f := file.File()
f.Open("registro.txt", "w")
f.WriteLine("inizio")
os.Exec("echo in mezzo", wait := true, output := f)
f.WriteLine("fine")
f.Close()

f.Open("registro.txt")
? f.Read()
os.Exec("cat", wait := true, input := f)
```

```output
inizio
in mezzo
fine
```

Senza `wait` non usare il file finché il programma non ha finito: scriverebbero tutti e due. Un `file.MemFile` non si può passare, perché esiste solo dentro
cpl2.

## 10. Aspettare

```cpl2
import os

var int! lento := os.Exec("sleep 0.3; exit 2")
var int! svelto := os.Exec("exit 1")
? "intanto..."
? os.Wait(lento, 50), " ", os.Error()
? os.Wait(svelto)
? os.Wait(lento)
```

```output
intanto...
nil timed out
1
2
```

`os.Wait(pid)` aspetta la fine e dà il codice di uscita. Con un secondo argomento aspetta al massimo quei millisecondi, poi dà `nil`, e si può riprovare. Il
codice si può chiedere una volta sola.

I programmi non aspettati continuano anche quando cpl2 finisce.

## 11. Gli stati e `verify`

Un `Pipe` ha gli stati di un `File`: `Closed`, `Opened`, `Readable`, `Writable`. Si leggono (`p.Readable`), si affermano (`state p.Readable`), si usano in
`switch state` e come tipi (`file.Pipe.Readable`).

`verify` li segue. `Exec` apre i `Pipe` solo se riesce, quindi vuole che il risultato sia controllato:

```cpl2
import os
import file

proc sicura()
  var file.Pipe! p := file.Pipe()
  if os.Exec("echo ciao", wait := true, output := p) = 0
    ? p.Read()
  end
end

proc distratta()
  var file.Pipe! p := file.Pipe()
  os.Exec("echo ciao", wait := true, output := p)
  ? p.Read()
end

sicura()
distratta()
```

```output
ciao
ciao
```

```
$ ./cpl2-verify m.pcd
m:14: pre of Pipe.Read not proved
verify: 2 proved, 0 refuted, 1 not proved
```

## 12. Tutte le operazioni

In `os`:

| | |
|---|---|
| `Exist(nome)`, `IsDir(nome)` | c'è un file o una cartella; è una cartella |
| `IsLink(nome)` | è un collegamento simbolico, anche rotto. Da guardare prima di entrare in una cartella per cancellarla: `Delete` toglie il collegamento, non quello che indica |
| `Delete(nome)` | cancella un file |
| `Rename(vecchio, nuovo)` | cambia nome |
| `ReadOnly(nome)`, `ReadOnly(nome, b)` | è di sola lettura; lo cambia |
| `Copy(da, a)`, `Move(da, a)` | copia, sposta un file |
| `Dir(nome := "*", files := true, dirs := true, split := false)` | i nomi in una cartella |
| `DirCount(..., recursive := false)` | quanti sono |
| `Md(cartella)`, `Rd(cartella)` | crea, toglie una cartella |
| `Cd()`, `Cd(cartella)` | la cartella corrente; la cambia |
| `Exec(cmd, show := 1, wait := false, run16 := "", dir, input, output, error)` | lancia un programma |
| `Wait(pid, timeout)` | aspetta che finisca |
| `SystemInfo()` | un dict con `platform`, `name`, `version` |
| `UserName()`, `ProgramDataPath()` | l'utente; la cartella dei dati comuni (solo Windows, altrove `""`) |
| `Error()` | perché l'ultima operazione non è riuscita |
| `SLASH`, `NEW_LINE` | la barra e il fine riga del sistema |
| `PLATFORM_WIN`, `PLATFORM_UNIX` | i valori di `SystemInfo()["platform"]` |

`show` conta solo su Windows (come si apre la finestra), `run16` non fa niente.

In `file`: `Path`, `Name`, `Ext`, `Time`, `SetTime`, `Touch`, `Delete`, `Rename`, `ReadOnly`.

Di un `file.Pipe`: `Read`, `ReadAll`, `Eof`, `Write(testo := "", newline := true)`, `WriteLine(testo := "")`, `Close`, `Open`. `Open()` non apre: dice se è
aperto, come nel vecchio cpl.

Errori a runtime:

| messaggio | quando |
|---|---|
| `Read: the pipe is not open for reading` | il `Pipe` è chiuso, o in scrittura (anche `ReadAll`, `Eof`) |
| `Read: end of file` | non c'è più niente: chiedi prima `Eof()` |
| `Write: the pipe is not open for writing` | il `Pipe` è chiuso, o in lettura |
| `Write: the program is no longer reading` | il programma è finito, o ha chiuso il suo input |
| `Exec: output: the pipe is already open` | manca un `Close` |
| `Exec: input: nobody could write to the pipe while waiting` | un `Pipe` nuovo in `input` con `wait := true` |
| `Exec: the same pipe is both input and output` | servono due `Pipe` |
| `Exec: input: the file is not open for reading` | un `File` nel modo sbagliato |
| `Exec: input: a MemFile cannot be used by another program` | serve un file vero |
| `Exec: cmd has no program` | l'array è vuoto |
| `Wait: timeout is negative` | |

## 13. Differenze dal vecchio cpl

- `Exec` accetta anche un array, e non si blocca quando un programma stampa molto.
- `Wait(pid, timeout)` prende un numero e dà il codice di uscita; nel vecchio prendeva un array e il codice si chiedeva con `TRUE`. Più programmi si aspettano insieme con i thread (`docs/thread in cpl2.md` 10).
- `Dir` di una cartella che non si legge è `nil`; nel vecchio era un array vuoto. I nomi sono in ordine.
- `DirCount` ricorsivo entra in tutte le cartelle, anche in quelle che non passano il filtro.
- `Delete` non cancella mai una cartella.
- `file.Time` dà un `datetime`, non un testo; per cambiare la data c'è `file.SetTime`. Le date di creazione e di accesso non ci sono.
- `Close` su un `Pipe` già chiuso non è un errore.

## 14. Cosa non c'è ancora

- Fermare un programma lanciato.
- Leggere e cambiare le variabili di ambiente.
- Cancellare una cartella con quello che contiene.
- I permessi, oltre alla sola lettura.
- `Save` e `Retrieve` su un `Pipe`.
- La prova su Windows: il codice c'è, ma non è mai stato compilato.
