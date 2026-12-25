## Why
cpl2 non sa leggere ne' scrivere archivi zip, che nel vecchio cpl avevano un modulo. Serve soprattutto estrarre in fretta un solo file da un archivio molto grande (500 MB, 100.000 file): il vecchio modulo ci mette circa 250 ms, perche' prima apre uno per uno tutti i file dell'archivio.

## What Changes
- Modulo nativo `zip` con i nomi del vecchio cpl: `Open`, `Crc32`, il tipo `Zip` con `Open`, `Close`, `ExtractFile`, `Extract`, `Dir`, `OpenFile`, `CompressFile`, `Compress`, `Name`, `Mode`, le quattro costanti dei modi, `z["nome"]` e `for each f, nome in z`.
- L'indice dell'archivio si legge una volta sola e tutto insieme: un file fra 100.000 si estrae in pochi millisecondi.
- `z["nome"]` e il `for each` danno un `file.MemFile`, senza file temporanei su disco.
- `Extract` salta i nomi che uscirebbero dalla cartella (`../x`, `/etc/x`) e da' `false`; con `unsafe := true` li estrae.
- In piu': `Has(name)`, `Error`, gli stati `Opened`, `Closed`, `Readable`, `Writable`.
- I sorgenti di zlib 1.4 e minizip entrano nella cartella `zlib/` e si compilano con `make`.
- **BREAKING** un modulo dell'utente chiamato `zip` non si puo' piu' importare, come per `socket`, `ipc` e `param`.

## Impact
- Spec: `zip-module` (nuova), `foreach-statement`, `contract-verifier`, `elaborate-tool`, `builtin-descriptions`, `pure-functions`.
- Nessun pcode nuovo e nessuna versione nuova: i `.pcd` di prima girano come prima.
- Codice: `archivio.cpp`/`archivio.h` (nuovi), `zlib/` (nuova), `Makefile`, `interpreter.cpp`, `parser.c` (`moduliInterni[]`), `verify.cpp`, `elaborate.cpp`, `nativi/zip.cpl`, `verify_test.sh`, `nativi_test.sh`, manuali.
- Il comando per compilare l'interprete a mano si allunga: va aggiunta la libreria di `zlib/`.
