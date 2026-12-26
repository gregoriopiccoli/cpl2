## Com'era
`os.Exec` del vecchio cpl fa `fork` e lancia `sh -c <comando>`. Con `wait := TRUE` aspetta e da' il codice di uscita, altrimenti il numero del processo, da passare a `Wait([pid])`. `input`, `output`, `error` sono `file.Pipe`, che si leggono a 256 byte per volta.

Ha un blocco possibile: un canale tiene circa 64 KB. Con `wait := TRUE` e un programma che stampa di piu', cpl aspetta la fine del programma e il programma aspetta che qualcuno legga. Lo stesso succede scrivendo molto a un programma che intanto stampa.

Misure su questa macchina (200 lanci di un programma che non fa niente, aspettandone la fine):

| Metodo | cpl2 piccolo | cpl2 con 500 MB in memoria |
|---|---|---|
| `fork` e shell (il vecchio) | 0,55 ms | 0,74 ms |
| `posix_spawn` e shell | 0,51 ms | 0,49 ms |
| `posix_spawn` senza shell | 0,23 ms | 0,25 ms |

200 MB letti da un canale: 230 ms a 256 byte per volta, 160-170 ms a 64 KB.

## Decisioni

### D1. `sistema.cpp`, che non conosce l'interprete
Come `rete.cpp` e `archivio.cpp`: nomi, byte e processi, senza oggetti di cpl2 ne' GC. Percorsi con `std::filesystem`, UTF-8 anche su Windows.

### D2. Lanciare
- `posix_spawn`: il costo non dipende da quanta memoria usa cpl2. Su Windows `CreateProcess`.
- `Exec(cmd, show := 1, wait := false, run16 := "", dir, input, output, error)`, nell'ordine del vecchio. `cmd` e' una `str`, che va alla shell, o un `array[str]`, programma e argomenti, che non ci va: piu' veloce, e un argomento con spazi, `;` o `*` resta un argomento. `show` vale solo su Windows; `run16` si accetta e non fa niente.
- Risultato: il codice di uscita con `wait := true`, il numero del processo senza; `nil` se il programma non parte (solo con la lista: la shell parte sempre e da' 127) o e' stato interrotto da un segnale. Il motivo e' in `os.Error()`.
- Prima di lanciare si scrive quello che cpl2 ha ancora da stampare, cosi' le uscite restano in ordine.

### D3. `file.Pipe`
- `file.Pipe()` ne crea uno chiuso. Lo apre `os.Exec`: in scrittura se passato a `input`, in lettura se passato a `output` o `error`. Lo stesso `Pipe` puo' andare a `output` e a `error`: le due uscite si mescolano.
- Metodi: `Open()` (come nel vecchio: dice se e' aperto), `Read`, `ReadAll`, `Eof`, `Write(data := "", line := true)`, `WriteLine`, `Close`. `Write` va a capo da solo come nel vecchio; quello di `File` no. Le regole di lettura sono quelle di `File`: `Read` oltre la fine e' un errore, `Eof()` aspetta finche' non si sa.
- Stati `Opened`, `Closed`, `Readable`, `Writable`, come `File`.
- Non e' un sottotipo di `File`: non ha un nome, un modo ne' un `Open` che apre.
- `Close` su un `Pipe` gia' chiuso non fa niente, come per `File`; nel vecchio era un errore. Chiudere quello in scrittura dice al programma che l'input e' finito.
- Scrivere a un programma gia' finito e' l'errore `Write: the program is no longer reading`, non la morte di cpl2 per il segnale `SIGPIPE`. Il segnale si blocca solo intorno alla scrittura: `./interpreter prog | head` resta com'e'.

### D4. Senza blocchi
I `Pipe` di uno stesso `Exec` si conoscono. Mentre cpl2 aspetta su uno (una `Write` che non passa, una `Read`), legge e tiene in memoria quello che arriva dagli altri. Cosi' si puo' scrivere tutto l'input e poi leggere tutta l'uscita, qualunque siano le dimensioni.

Con `wait := true`, `output` ed `error` si raccolgono in memoria fino alla fine del programma, e poi si leggono con comodo. Questo copre il caso piu' comune, quindi non serve una funzione apposta:

```
var file.Pipe! p := file.Pipe()
if os.Exec(["git", "status"], wait := true, output := p) = 0
  ? p.ReadAll()
end
```

`input` con un `Pipe` nuovo e `wait := true` e' un errore: nessuno potrebbe scriverci, e nel vecchio il programma restava fermo. Senza `wait`, la memoria usata resta piccola: si legge quando il programma lo chiede.

### D5. File e catene
- `output := f` con un `File` aperto in scrittura, o `input := f` con uno in lettura: il programma usa direttamente quel file, e i dati non passano da cpl2. Un `File` letto a meta' continua da dove era arrivato. Un `MemFile` e' un errore.
- Un `Pipe` in lettura puo' essere l'`input` di un altro `Exec`: i due programmi si parlano direttamente e il `Pipe` diventa chiuso. Se una parte e' gia' in memoria (cpl2 ne ha letto qualcosa, o l'ha svuotato aspettando altro: D4) si raccoglie il resto fino alla fine e il secondo programma lo legge da un file temporaneo senza nome. Un errore dipenderebbe dai tempi: lo stesso programma a volte andrebbe e a volte no.

### D6. Aspettare
- `os.Wait(pid, timeout)` da' il codice di uscita, o `nil` se il tempo (millisecondi) scade o il processo non e' uno lanciato da `Exec`. Il codice si puo' chiedere una volta sola. Sostituisce `Wait([pid], TRUE)` del vecchio, che serviva anche per i thread.
- I processi finiti si raccolgono da soli al lancio successivo e a ogni `Wait`, solo quelli nostri.
- A fine programma quelli ancora in corso continuano, come nel vecchio.

### D7. Che cosa eredita il programma lanciato
Solo input, output ed errore. Oggi `fopen` lascia passare i file aperti: un figlio terrebbe aperto un file che cpl2 ha chiuso. `interpreter.cpp` e `archivio.cpp` li aprono in modo che non passino; `rete.cpp` lo fa gia'. I segnali restano quelli con cui e' partito cpl2: l'unico che trattiene, `SIGPIPE`, lo trattiene solo dentro una `Write`.

### D8. File
- `Exist` vale anche per una cartella (`file.Exist` resta solo per i file). `ReadOnly(name, set)` legge o cambia; `nil` se il file manca.
- `Delete` cancella un file; nel vecchio, su Linux, anche una cartella vuota: per quella c'e' `Rd`. `Rename` sostituisce la destinazione se c'e', come il vecchio su Linux, anche su Windows.
- `Copy` scrive accanto alla destinazione e poi rinomina: se non riesce, quello che c'era resta. Tiene i permessi. Una copia su se stesso aggiorna la data, come nel vecchio.
- `Move` rinomina; fra due dischi copia e poi cancella.
- Tutte danno `bool`. Il motivo dell'ultimo `false` o `nil` del modulo, `Exec` compresa, e' in `os.Error()`, `""` se e' riuscita; vale anche per le stesse funzioni di `file`.
- `file.Delete`, `file.Rename`, `file.ReadOnly` sono le stesse di `os`, come nel vecchio.

### D9. Cartelle
- `Dir(name := "*", files := true, dirs := true, split := false)`: `name` e' la cartella seguita dal filtro, `"doc/*.txt"`. Solo nomi, in ordine alfabetico, senza `.` e `..`. `*.*` vale tutto, come su Windows e come il default del vecchio. `nil` se la cartella non si legge. Con `split` un dict con `files` e `dirs`.
- `"doc"` senza barra e' un filtro, come nel vecchio: per il contenuto si scrive `"doc/"`.
- `DirCount(..., recursive := false)`: `int`, o un dict con `split`. Ricorsivo, il filtro sceglie che cosa contare ma si entra in tutte le cartelle; nel vecchio si entrava solo in quelle che passavano il filtro. I collegamenti a cartelle non si seguono.
- `Md` crea una cartella sola; `Rd` ne toglie una vuota. Niente cancellazione ricorsiva.
- `Cd()` da' la cartella corrente, `Cd(dir)` la cambia. Dopo `Cd`, import, `Retrieve`, `--jit` e `param.WorkingPath()` devono valere come prima: al primo cambio l'interprete rende assoluti i suoi percorsi relativi.

### D10. Nomi e date in `file`
- `Path("a/b.txt")` = `a/`, `Name` = `b`, `Ext` = `.txt`: insieme ridanno il nome. `.profile` non ha estensione. Sono testo: non guardano il disco, ma non sono dichiarate pure perche' stanno in `file`.
- `Time(name, utc := false)` da' un `datetime`, o `nil`; il vecchio dava una stringa `YYYYMMDDhhmmss`. I confronti `file.Time(a) < file.Time(b)` si scrivono uguali, ma con `nil` sono un errore, mentre il vecchio dava `""`. `SetTime(name, time, utc := false)` cambia la data di modifica: nel vecchio era un altro uso di `Time`. Le date di accesso e di creazione non ci sono: la seconda su Linux non era quella vera.
- `Touch(name)` mette la data di adesso.

### D11. Sistema
`SystemInfo()`: dict con `platform`, `name`, `version`. `UserName()`: `str` o `nil`. `ProgramDataPath()`: `""` fuori da Windows, come nel vecchio. `NEW_LINE` e' `"\r\n"` su Windows, altrimenti il carattere 10.

### D12. `verify`, `elaborate`, C++
- `verify`: genere `#pipe` con il modo, come `File`. `os.Exec` apre i `Pipe` che riceve solo se riesce, quindi dopo la chiamata il loro modo e' quello giusto o chiuso secondo il risultato. Obblighi `pre of Pipe.<metodo>`. Nessuna funzione di `os` cambia variabili del programma.
- `elaborate` non esegue un programma che importa `os` senza `--run`.
- Niente e' puro. In `native auto` sono passi dell'interprete. `Save` rifiuta un `Pipe`, `Clone` lo condivide.

## Non fatto
Fermare un programma lanciato; variabili di ambiente; cancellare una cartella con il suo contenuto; permessi oltre a sola lettura; aspettare piu' programmi insieme; dati binari oltre a quello che gia' fanno le stringhe; `Save` e `Retrieve` su un `Pipe`.
