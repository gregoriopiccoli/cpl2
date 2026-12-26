# Gli archivi zip in cpl2

Un archivio **zip** contiene più file, di solito compressi, in un file solo. Il modulo nativo `zip` li legge e li scrive, senza bisogno di altri
programmi: un archivio fatto da cpl2 si apre ovunque, e cpl2 apre quelli fatti da altri.

I nomi delle funzioni sono quelli del vecchio cpl. La descrizione breve di ogni funzione è in `nativi/zip.cpl`.

Ogni blocco `cpl2` è un programma intero e il blocco `output` che lo segue è quello che stampa con `./interpreter -c`. Gli esempi creano i loro file
nella cartella corrente: conviene provarli in una cartella vuota.

## Indice

1. Il primo archivio
2. Aprire e chiudere
3. Estrarre un file
4. Leggere senza estrarre
5. Estrarre tutto
6. Nomi pericolosi
7. Aggiungere file
8. Aggiungere una cartella
9. Archivi grandi
10. Che cosa può non riuscire
11. Gli stati e `verify`
12. Tutte le operazioni
13. Errori
14. Differenze dal vecchio cpl
15. Cosa non c'è ancora

---

## 1. Il primo archivio

Questo programma crea un file, lo mette in un archivio, poi riapre l'archivio e lo rilegge:

```cpl2
import zip
import file

var file.File! f := file.File()
f.Open("saluti.txt", "w")
f.WriteLine("ciao")
f.Close()

var zip.Zip! z := zip.Zip()                -- uno Zip chiuso
if z.Open("prova.zip", "w")                -- "w": un archivio nuovo
  z.CompressFile("saluti.txt")
  z.CompressFile("saluti.txt", "it/buongiorno.txt")      -- con un altro nome
  z.Close()                                -- solo ora l'archivio è completo
end

if z.Open("prova.zip")                     -- senza modo: in lettura
  ? z.Dir()
  ? z["it/buongiorno.txt"].Read()
  z.Close()
end
```

```output
[saluti.txt,it/buongiorno.txt]
ciao
```

Un archivio non contiene cartelle vere e proprie: contiene nomi, e in un nome `/` separa le cartelle.

## 2. Aprire e chiudere

Uno `Zip` si apre in un modo solo alla volta, o in lettura o in scrittura:

| modo | costante | che cosa fa |
|---|---|---|
| `"r"` | `zip.EXTRACT_FROM_ZIP` | legge un archivio che c'è già; vale se il modo non si scrive |
| `"w"` | `zip.CREATE_NEW_ZIP` | crea un archivio nuovo; **se il file c'è già lo svuota** |
| `"a"` | `zip.APPEND_TO_ZIP` | aggiunge file a un archivio che c'è già |
| `"x"` | `zip.CREATE_ZIP_AT_END` | crea un archivio in coda a un file che non è uno zip, per esempio un programma |

Ci sono due modi di aprire:

- `z.Open(nome, modo)`, su uno `Zip` chiuso, dà `true` o `false`; il motivo di un `false` è in `z.Error`;
- `zip.Open(nome, modo)` dà uno `Zip` già aperto, oppure `nil`, senza il motivo.

```cpl2
import zip

var zip.Zip! z := zip.Zip()
if not z.Open("manca.zip")
  ? z.Error
end

var zip.Zip w := zip.Open("nuovo.zip", zip.CREATE_NEW_ZIP)
if w <> nil
  ? w, " ", w.Name, " ", w.Mode
  ? w.Close(), " ", w
end
```

```output
cannot open manca.zip: No such file or directory
<Zip nuovo.zip w> nuovo.zip w
true <Zip closed>
```

`Close()` conta soprattutto in scrittura: scrive l'indice in fondo all'archivio, e dà `false` se non ci riesce, per esempio a disco pieno. Uno `Zip`
lasciato aperto si chiude da solo alla fine del programma, ma nessuno saprebbe se è andata bene.

> Con `"a"` l'indice si riscrive alla chiusura. Se il programma viene interrotto prima, **l'archivio che c'era va perso**: di un archivio importante
> conviene fare una copia.

## 3. Estrarre un file

`ExtractFile(nome, save_as)` estrae un file dove si vuole, e crea le cartelle che mancano. Senza `save_as` il file finisce nella cartella corrente con
la sola ultima parte del nome.

```cpl2
import zip
import file

var file.File! f := file.File()
f.Open("a.txt", "w")
f.Write("abc", false)
f.Close()
var zip.Zip! z := zip.Zip()
z.Open("e.zip", "w")
z.CompressFile("a.txt", "dati/2026/a.txt")
z.Close()

z.Open("e.zip")
? z.ExtractFile("dati/2026/a.txt", "copie/nuova/a.txt")
? z.ExtractFile("dati/2026/a.txt")                         -- in ./a.txt
if not z.ExtractFile("dati/2027/a.txt", "x.txt")
  ? z.Error
end

var int crc
z.ExtractFile("dati/2026/a.txt", "b.txt", crc32 := @crc)
? crc, " ", zip.Crc32("b.txt")

var file.File c := z.OpenFile("dati/2026/a.txt", "c.txt")  -- estrae e apre in lettura
if c <> nil
  ? c.ReadAll()
  c.Close()
end
z.Close()
```

```output
true
true
file 'dati/2027/a.txt' not found
891568578 891568578
abc
```

- Il file estratto prende la data che ha nell'archivio, con la precisione di 2 secondi. Con `touch := true` prende quella di adesso.
- Prima di comparire il contenuto viene **controllato**. Se i dati sono rovinati il risultato è `false`, e un file che c'era già con quel nome resta com'era.
- `crc32 := @c` riceve il codice di controllo del file; `zip.Crc32(nome)` calcola lo stesso numero per un file su disco. Servono a sapere se un file è
  cambiato rispetto all'archivio.

## 4. Leggere senza estrarre

`z[nome]` legge un file in memoria, senza scrivere niente su disco. Il risultato è un `file.MemFile` in lettura, che si usa come ogni altro file:

```cpl2
import zip
import file

var file.File! f := file.File()
f.Open("spese.txt", "w")
f.WriteLine("pane 3")
f.WriteLine("libro 12")
f.Close()
var zip.Zip! z := zip.Zip()
z.Open("m.zip", "w")
z.CompressFile("spese.txt")
z.CompressFile("spese.txt", "vecchie/spese.txt")
z.Close()

z.Open("m.zip")
if z.Has("spese.txt")
  var any g := z["spese.txt"]
  while not g.Eof()
    ? "- ", g.Read()
  end
end

for each any g, str nome in z
  ? nome, ": ", g.ReadAll().Len, " caratteri"
end
z.Close()
```

```output
- pane 3
- libro 12
spese.txt: 16 caratteri
vecchie/spese.txt: 16 caratteri
```

- Un nome che manca è un **errore**, come una chiave che manca in un dict: se non si è sicuri, prima `z.Has(nome)`.
- `for each` dà tutti i file nell'ordine dell'archivio, con il loro nome come chiave, e salta le cartelle. Per i soli nomi basta `z.Dir()`, che non legge
  i contenuti.
- Durante il ciclo l'archivio deve restare aperto.
- Il contenuto sta tutto in memoria: per un file enorme è meglio `ExtractFile`.

## 5. Estrarre tutto

`Extract(root)` estrae l'archivio intero in una cartella, creandola se manca. Con una lista di nomi estrae solo quelli.

```cpl2
import zip
import file

var file.File! f := file.File()
f.Open("a.txt", "w")
f.Write("abc", false)
f.Close()
var zip.Zip! z := zip.Zip()
z.Open("t.zip", "w")
z.CompressFile("a.txt", "uno.txt")
z.CompressFile("a.txt", "d/due.txt")
z.Close()

z.Open("t.zip")
? z.Extract("tutto"), file.Exist("tutto/d/due.txt")
? z.Extract("alcuni", ["uno.txt", "tre.txt"]), file.Exist("alcuni/uno.txt")
? z.Error
? z.Extract("piatto", keep_relative_path := false), file.Exist("piatto/due.txt")
z.Close()
```

```output
truetrue
falsetrue
file 'tre.txt' not found
truetrue
```

Un file che non riesce **non ferma gli altri**: il risultato è `true` solo se sono riusciti tutti, ed `Error` parla del primo che ha fallito. Con
`keep_relative_path := false` i file finiscono tutti direttamente nella cartella; se due hanno lo stesso nome resta l'ultimo.

I file che ci sono già vengono sostituiti.

## 6. Nomi pericolosi

Chi prepara un archivio può metterci nomi come `../../x` o `/etc/x`. Attaccati alla cartella di destinazione, scriverebbero fuori da quella cartella.
Per questo `Extract` li salta:

```cpl2
import zip
import file

var file.File! f := file.File()
f.Open("a.txt", "w")
f.Write("abc", false)
f.Close()
var zip.Zip! z := zip.Zip()
z.Open("s.zip", "w")
z.CompressFile("a.txt", "buono.txt")
z.CompressFile("a.txt", "../fuori.txt")
z.Close()

z.Open("s.zip")
? z.Extract("x/dentro"), " ", z.Error
? file.Exist("x/dentro/buono.txt"), file.Exist("x/fuori.txt")

-- mi fido di questo archivio
? z.Extract("x/dentro", unsafe := true), file.Exist("x/fuori.txt")

-- la destinazione la scelgo io: va sempre bene
? z.ExtractFile("../fuori.txt", "x/scelto.txt")
z.Close()
```

```output
false unsafe name: ../fuori.txt
truefalse
truetrue
true
```

- `unsafe := true` attacca il nome alla cartella così com'è: `..` sale davvero, e `/etc/x` finisce in `x/dentro/etc/x`. Va usato solo con archivi di cui ci si fida.
- `z[nome]`, `Has` e `Dir` non scrivono su disco e accettano qualunque nome.
- Con `keep_relative_path := false` conta solo l'ultima parte del nome, quindi nessun file può uscire dalla cartella.

## 7. Aggiungere file

`CompressFile(file, store_as, compression_level)` aggiunge un file. Senza `store_as` il nome nell'archivio è il solo nome del file, senza le cartelle.

```cpl2
import zip
import file

var file.File! f := file.File()
f.Open("a.txt", "w")
f.Write("prima", false)
f.Close()
f.Open("b.txt", "w")
f.Write("dopo", false)
f.Close()

var zip.Zip! z := zip.Zip()
z.Open("g.zip", "w")
? z.CompressFile("a.txt", compression_level := 9)
? z.CompressFile("manca.txt")
z.Close()

z.Open("g.zip", "a")                       -- aggiunge
z.CompressFile("b.txt", "a.txt")
z.CompressFile("b.txt")
z.Close()

z.Open("g.zip")
? z.Dir(), " ", z["a.txt"].ReadAll()
z.Close()
```

```output
true
false
[a.txt,a.txt,b.txt] dopo
```

- Il livello va da 0 (nessuna compressione, il più veloce) a 9 (la massima, il più lento). `-1`, che vale se non si scrive, è un buon compromesso. Per
  file già compressi, come le immagini JPEG, conviene 0.
- Aggiungere un nome che c'è già **non sostituisce** il vecchio: restano tutti e due, e chi legge trova l'ultimo.
- Un file scritto dal programma va chiuso (`f.Close()`) **prima** di aggiungerlo: fino ad allora il testo può non essere ancora su disco.
- Per mettere nell'archivio un testo che il programma ha in memoria bisogna prima scriverlo in un file.

## 8. Aggiungere una cartella

`Compress(dir)` aggiunge i file di una cartella e delle sue sottocartelle:

```cpl2
import zip
import file

var file.File! f := file.File()
f.Open("a.txt", "w")
f.Write("abc", false)
f.Close()
var zip.Zip! z := zip.Zip()

-- per avere una cartella da comprimere
z.Open("k.zip", "w")
for each str n in ["guida.md", "note.txt", "figure/una.txt"]
  z.CompressFile("a.txt", n)
end
z.Close()
z.Open("k.zip")
z.Extract("doc")
z.Close()

z.Open("doc.zip", "w")
? z.Compress("doc")
? z.Compress("doc", "*.md", prefix_path := "manuali")
? z.Compress("doc", recursive := false, prefix_path := "sopra")
? z.Compress(files := ["a.txt"], prefix_path := "altri")
z.Close()

z.Open("doc.zip")
for each str n in z.Dir()
  ? n
end
z.Close()
```

```output
true
true
true
true
figure/una.txt
guida.md
note.txt
manuali/guida.md
sopra/guida.md
sopra/note.txt
altri/a.txt
```

| parametro | |
|---|---|
| `dir` | la cartella; il suo nome non entra nei nomi dell'archivio |
| `filter` | quali file: `*` vale qualunque testo, `?` un carattere solo |
| `files` | altri file da aggiungere, uno per uno, prima di quelli della cartella |
| `recursive` | `false`: senza le sottocartelle |
| `store_empty_dir` | `true`: anche le sottocartelle in cui non c'è niente da aggiungere |
| `keep_relative_path` | `false`: solo i nomi dei file, senza cartelle né `prefix_path` |
| `prefix_path` | una cartella dell'archivio in cui mettere tutto |
| `compression_level` | come in `CompressFile` |

I file si aggiungono in ordine alfabetico. Se l'archivio che si sta scrivendo è nella cartella stessa, viene saltato. Come `Extract`, `Compress` non si
ferma al primo file che non riesce.

## 9. Archivi grandi

In fondo a ogni archivio c'è un **indice** con i nomi e le posizioni dei file. La prima ricerca lo legge una volta sola e lo tiene in memoria; poi si legge
soltanto il file chiesto. La dimensione degli altri file non conta: da un archivio di 461 MB con 100.000 file, estrarne uno ha richiesto 6 ms, con
l'archivio già nella memoria del sistema.

Perciò, per estrarre molti file, si apre l'archivio **una volta** e lo si tiene aperto:

```cpl2
import zip
import file

var file.File! f := file.File()
f.Open("a.txt", "w")
f.Write("abc", false)
f.Close()
var zip.Zip! z := zip.Zip()
z.Open("molti.zip", "w")
for int i := 1 to 5000
  z.CompressFile("a.txt", "f/" + Str(i) + ".txt")
end
z.Close()

z.Open("molti.zip")                        -- fuori dal ciclo
var int! trovati := 0
for int i := 100 to 5000 step 100
  if z.ExtractFile("f/" + Str(i) + ".txt", "estratto.txt")
    trovati := trovati + 1
  end
end
? trovati, " su ", z.Dir().Len
z.Close()
```

```output
50 su 5000
```

Riaprirlo a ogni giro darebbe lo stesso risultato, ma rileggerebbe ogni volta l'indice. Archivi e file possono superare i 4 GB, e i file di un archivio
possono essere più di 65.535.

## 10. Che cosa può non riuscire

Il modulo distingue due casi:

- **un errore del programma** (estrarre da un archivio chiuso, un modo che non esiste) ferma il programma con un errore, che si può prendere con `try`;
- **qualcosa che dipende dall'archivio o dal disco** (un file che manca, dati rovinati, disco pieno) dà `false` o `nil`, e il motivo è in `z.Error`.

Fanno eccezione `z[nome]`, il `for each` e `Dir`, che non hanno un `false` da dare: se il file manca o l'archivio è rovinato, danno un errore.

```cpl2
import zip
import file

var file.File! f := file.File()
f.Open("testo.txt", "w")
f.Write("non sono un archivio", false)
f.Close()
var zip.Zip! z := zip.Zip()
? z.Open("testo.txt"), " ", z.Error

try
  z.Extract("fuori")
catch (error e)
  ? e
end

z.Open("vuoto.zip", "w")
z.Close()
z.Open("vuoto.zip")
try
  ? z["a.txt"].Read()
catch (error e)
  ? e
end
z.Close()
```

```output
false testo.txt: not a zip archive
Extract: the archive is not open for reading
zip: file 'a.txt' not found
```

`Error` riguarda sempre l'ultima operazione: è `""` se è riuscita.

## 11. Gli stati e `verify`

Uno `Zip` ha gli stati di un `File`: `Closed` oppure `Opened`, e da aperto `Readable` o `Writable`. Si leggono come `bool`, si usano con `state` e `switch
state`, e sono tipi:

```cpl2
import zip

proc elenca(zip.Zip.Readable! z)           -- accetta solo un archivio aperto in lettura
  ? z.Dir().Len, " file"
end

var zip.Zip! z := zip.Zip()
z.Open("v.zip", "w")
? z.Writable, z.Readable
z.Close()
if z.Open("v.zip")
  state z.Readable
  elenca(z)
  z.Close()
end
switch state z
  case Closed
    ? "chiuso"
  case Opened
    ? "aperto"
end
```

```output
truefalse
0 file
chiuso
```

`verify` segue gli stati senza eseguire il programma, e trova le operazioni fatte su un archivio chiuso o aperto nel modo sbagliato. In
`archivi.cpl`:

```cpl2 file=archivi.cpl
import zip

proc sicura(str! nome)
  var zip.Zip! z := zip.Zip()
  if z.Open(nome)
    z.Extract("out")
    z.Close()
  end
end

proc distratta(str! nome)
  var zip.Zip! z := zip.Zip()
  z.Open(nome)                             -- e se non riesce?
  z.Extract("out")
end

proc sbagliata()
  var zip.Zip! z := zip.Zip()
  z.Extract("out")
end
```

```
$ ./verify archivi
archivi:14: pre of Zip.Extract not proved
  possible counterexample: nome = <other value>
archivi:19: pre of Zip.Extract refuted
verify: 1 proved, 1 refuted, 1 not proved
```

Se ci sia un certo file nell'archivio non si può sapere prima: `z["a.txt"]` è sempre `key not proved`. I dettagli sono in `docs/verify in cpl2.md` 5.4.

`elaborate` non esegue da solo un programma che importa `zip`, perché legge e scrive file: serve `--run`.

## 12. Tutte le operazioni

Del modulo:

| | |
|---|---|
| `zip.Zip()` | uno `Zip` chiuso |
| `zip.Open(name, mode := "r")` | uno `Zip` aperto, o `nil` |
| `zip.Crc32(name)` | il codice di controllo di un file su disco, o `nil` se non si legge |

Di uno `Zip`, in qualunque stato:

| | |
|---|---|
| `Open(name, mode := "r")` | `bool`; lo `Zip` deve essere chiuso |
| `Close()` | `bool`; su uno `Zip` chiuso non fa niente |
| `Name`, `Mode` | nome e modo dati a `Open`, `""` se è chiuso |
| `Error` | perché l'ultima operazione non è riuscita |
| `Opened`, `Closed`, `Readable`, `Writable` | gli stati |

In lettura:

| | |
|---|---|
| `Dir(files := true, dirs := false)` | i nomi, nell'ordine dell'archivio; una cartella finisce con `/` |
| `Has(name)` | `true` se il file c'è |
| `z[name]` | il contenuto, un `file.MemFile` |
| `for each any f, str nome in z` | tutti i file |
| `ExtractFile(name, save_as, touch := false, crc32)` | `bool`; `crc32` si passa con `@` |
| `OpenFile(name, save_as, touch := false)` | un `file.File` in lettura, o `nil` |
| `Extract(root := ".", files, keep_relative_path := true, touch := false, unsafe := false)` | `bool` |

In scrittura:

| | |
|---|---|
| `CompressFile(name, store_as, compression_level := -1)` | `bool` |
| `Compress(dir, filter := "*", files, recursive := true, store_empty_dir := false, keep_relative_path := true, prefix_path := "", compression_level := -1)` | `bool` |

Nei nomi cercati le maiuscole contano, e `\` vale `/`.

## 13. Errori

Gli errori che fermano il programma:

| messaggio | perché |
|---|---|
| `Extract: the archive is not open for reading` (e gli altri metodi) | l'archivio è chiuso, o aperto in scrittura; con `z[nome]` comincia con `zip:` |
| `CompressFile: the archive is not open for writing` | è chiuso, o aperto in lettura |
| `Open: the archive is already open` | prima serve `Close()` |
| `Open: invalid mode: q` | il modo è `"r"`, `"w"`, `"a"` o `"x"` |
| `zip: file 'b.txt' not found` | `z["b.txt"]` di un file che manca |
| `CompressFile: compression_level is not between -1 and 9: 10` | |

I testi di `z.Error` più comuni (la parte dopo i due punti, quando viene dal sistema, cambia da una macchina all'altra):

| `z.Error` | perché |
|---|---|
| `cannot open a.zip: No such file or directory` | il file non c'è, o non si può leggere |
| `a.txt: not a zip archive` | il file c'è ma non è uno zip |
| `file 'b.txt' not found` | il nome non è nell'archivio |
| `unsafe name: ../x` | un nome pericoloso saltato da `Extract` |
| `'a.txt': the data are damaged` | il contenuto non passa il controllo |
| `the archive index is damaged` | l'archivio è rovinato |
| `'a.txt': the file is encrypted` | serve una password: non è previsto |
| `'a.txt': unsupported compression method 12` | l'archivio usa una compressione diversa da quella comune |
| `cannot add the archive to itself` | |

## 14. Differenze dal vecchio cpl

I programmi semplici girano senza modifiche. Cambia questo:

- un metodo chiamato nello stato sbagliato è un errore; prima dava `FALSE`;
- un modo sconosciuto è un errore; prima valeva come lettura;
- `Extract` salta i nomi pericolosi, a meno di `unsafe := true`; prima li estraeva sempre;
- i dati estratti si controllano;
- `z[nome]` e `for each` leggono in memoria, senza file temporanei;
- ci sono in più `Has`, `Error` e gli stati.

## 15. Cosa non c'è ancora

- Archivi con password.
- Aggiungere un testo dalla memoria, senza passare da un file.
- Togliere o sostituire un file di un archivio: bisogna rifarlo.
- Permessi e collegamenti simbolici di Unix.
- I nomi non UTF-8 di vecchi archivi restano byte per byte come sono.
- La versione per Windows è scritta ma non è ancora stata provata.
