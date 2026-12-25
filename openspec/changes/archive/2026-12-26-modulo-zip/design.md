## Com'era
Il vecchio `zipcpl.cpp` usa minizip. Per cercare un nome costruisce un dizionario la prima volta, ma lo fa con `open_next_file`, che apre ogni file dell'archivio: 100.000 letture sparse. `z["nome"]` e il `for each` estraggono in un file temporaneo. `Extract` attacca il nome memorizzato alla cartella senza guardarlo: `../../x` scrive fuori.

Misure (514 MB, 100.000 file, archivio gia' in memoria; dall'apertura all'ultimo file estratto):

| Metodo | Tempo |
|---|---|
| vecchio cpl | 236 ms |
| `unzLocateFile` di minizip (1.3.2) | 56 ms |
| indice letto in un colpo e tabella dei nomi | 3,4 ms |

Con la tabella pronta, ogni altro file costa circa 0,03 ms.

## Decisioni

### D1. zlib e minizip nei sorgenti
`zlib/` contiene i soli file che servono della 1.4, senza modifiche, con provenienza e sha256 in `LEGGIMI.txt`. Si compilano in `zlib/libzcpl2.a`, che `make` rifa' solo se cambiano. Cosi' non c'e' niente da installare, neanche su Windows. Non si usa la 1.2.8 del vecchio cpl, che ha difetti di sicurezza noti.

La 1.4 (novembre 2026) corregge difetti di minizip, fra cui archivi costruiti apposta che mostrano voci diverse da quelle viste da altri programmi e una doppia liberazione di memoria in scrittura. Il disegno non dipende dalla versione: passare a una nuova vuol dire sostituire i file.

### D2. `archivio.cpp`, che non conosce l'interprete
Come `rete.cpp`: una classe `archivio` che lavora su nomi e byte, senza oggetti di cpl2 ne' GC, usabile un domani da un thread. Le funzioni di lettura e scrittura passate a minizip sono nostre: posizioni a 64 bit e percorsi UTF-8 anche su Windows, senza `iowin32`.

### D3. L'indice
Alla prima ricerca (`ExtractFile`, `z[...]`, `Has`, `Dir`, ...) si legge la directory centrale con una sola lettura e si costruisce una tabella hash (`ankler/unordered_dense.h`, gia' usata per i dict) da nome a posizione. I nomi non si copiano: la tabella punta nell'indice in memoria, circa 14 MB per 100.000 file. L'estrazione passa da `unzGoToFilePos64`, quindi zip64, decompressione e CRC restano a minizip.

Ogni lunghezza letta si confronta con la fine dell'indice. Se le firme non tornano, o i nomi trovati non sono quanti ne dichiara l'archivio, la tabella si costruisce con le funzioni di minizip: piu' lenta, stesso risultato. `Open` non legge l'indice, quindi aprire costa sempre poco. Chi apre un archivio e lo tiene aperto paga la tabella una volta.

### D4. Aprire
- `zip.Open(name, mode := zip.EXTRACT_FROM_ZIP)` da' uno `Zip` aperto, o `nil`. `zip.Zip()` ne da' uno chiuso e `z.Open(...)` un `bool`; il motivo di un `false` e' in `z.Error`.
- Modi: `EXTRACT_FROM_ZIP` = `"r"`, `CREATE_NEW_ZIP` = `"w"`, `APPEND_TO_ZIP` = `"a"`, `CREATE_ZIP_AT_END` = `"x"` (in coda a un file che non e' uno zip). Un altro modo e' un errore a runtime, come per `file.Open`; il vecchio lo prendeva per lettura.
- `Open` su uno `Zip` aperto e' un errore, come per `File`.
- `Close()` da' `false` se la scrittura finale non riesce. Uno `Zip` non piu' raggiungibile si chiude da solo, e a fine programma pure: l'archivio in scrittura resta leggibile.

### D5. Stati ed errori
Stati `Opened`, `Closed`, `Readable`, `Writable`, come `File`: accessori, tipi (`zip.Zip.Readable`), `state`, `switch state`. Un metodo nello stato sbagliato e' un errore a runtime (`Extract: the archive is not open for reading`); il vecchio dava `false`, che nasconde un errore del programma. Quello che dipende dall'archivio o dal disco (manca il nome, dati rovinati, disco pieno) da' `false` o `nil`, con il motivo in `Error`.

### D6. Leggere
- `ExtractFile(name, save_as, touch := false, crc32@)`: senza `save_as` il file va nella directory corrente col solo nome; le cartelle di `save_as` si creano.
- `Extract(root, files, keep_relative_path := true, touch := false, unsafe := false)`: tutto, o i nomi di `files`; `true` solo se tutti riescono, e uno che fallisce non ferma gli altri. `Error` riguarda il primo.
- `OpenFile(name, save_as, touch)`: estrae e apre in lettura; un `File` o `nil`.
- `z["nome"]`: un `MemFile` in sola lettura col contenuto; un nome che manca e' un errore, come la chiave di un dict. `Has(name)` lo chiede prima. E' un `file.File`, quindi i programmi del vecchio cpl leggono allo stesso modo. Un file enorme sta tutto in memoria: per quello c'e' `ExtractFile`.
- `for each f, nome in z`: ogni file nell'ordine dell'archivio; le voci che sono cartelle si saltano (nel vecchio fermavano il ciclo).
- `Dir(files := true, dirs := false)`: i nomi, nell'ordine dell'archivio.
- I nomi si confrontano esattamente, maiuscole comprese; `\` nel nome cercato vale `/`. Con due voci uguali vale l'ultima, quella che resterebbe su disco estraendo tutto.

### D7. Dati rovinati
Si scrive in un file accanto a quello finale, che prende il suo nome solo dopo il controllo del CRC. Se qualcosa non va il file di prima, se c'era, resta com'era. Il vecchio non guardava il CRC. La dimensione dichiarata dall'archivio non si usa per riservare memoria.

### D8. Nomi pericolosi
Un nome e' pericoloso se, dopo aver cambiato `\` in `/`, comincia con `/`, ha una parte `..`, o contiene `:` su Windows.

- `Extract` li salta: gli altri file si estraggono, il risultato e' `false` e `Error` e' `unsafe name: ../x`.
- `Extract(..., unsafe := true)` li estrae come il vecchio cpl: il nome si attacca a `root`, e `..` sale. `/etc/x` finisce in `root/etc/x`.
- `ExtractFile(name, save_as)` e `OpenFile` accettano sempre qualunque nome: la destinazione la sceglie il programma. Senza `save_as` si usa solo l'ultima parte del nome, che non puo' uscire dalla directory corrente; se e' `..` o vuota il risultato e' `false`.
- `z["../x"]`, `Dir` e `for each` non scrivono su disco e non hanno limiti.
- Con `keep_relative_path := false` si usa solo l'ultima parte: nessun nome e' pericoloso.

### D9. Scrivere
- `CompressFile(name, store_as, compression_level := -1)`: senza `store_as` il solo nome del file. Una directory da' una voce che finisce con `/`.
- `Compress(dir, filter := "*", files, recursive := true, store_empty_dir := false, keep_relative_path := true, prefix_path := "", compression_level := -1)`: come il vecchio, archivio stesso escluso; i nomi in ordine alfabetico, cosi' lo stesso contenuto da' lo stesso archivio.
- Livello fuori da -1..9: errore a runtime.
- I nomi si scrivono in UTF-8 con il flag previsto dal formato. File oltre 4 GB: zip64.
- `"a"` riscrive l'indice in fondo: se il programma muore a meta' l'archivio va perso, come nel vecchio. E' scritto nel manuale.

### D10. Data e ora
Data di modifica nell'archivio con la precisione di 2 secondi del formato, ora locale; estraendo si rimette, salvo `touch := true`.

### D11. `verify`, `elaborate`, C++
- `verify`: genere `#zip` con il modo, come `File`; dopo `Open` dipende dal risultato. Obblighi `pre of Zip.<metodo>`. `ExtractFile` e gli altri non toccano variabili del programma, salvo `@crc32`. `for each` su uno `Zip` e' ammesso. `zip.Open` e `OpenFile` possono essere `nil`.
- `elaborate` non esegue un programma che importa `zip` senza `--run`, come per `file`.
- Niente nel modulo e' puro. In `native auto` sono passi dell'interprete. `Save` rifiuta uno `Zip`, `Clone` lo condivide.

## Non fatto
Password (mancavano anche prima); aggiungere un testo dalla memoria senza passare da un file; togliere o sostituire una voce; permessi e collegamenti simbolici di Unix; nomi non UTF-8 dei vecchi archivi, che restano byte per byte come sono; estrazione in parallelo, a cui il disegno si presta.
