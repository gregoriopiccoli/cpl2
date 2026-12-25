# Tasks

## 1. I sorgenti
- [x] 1.1 zlib 1.4 e minizip in `zlib/`, con sha256 controllato (D1)
- [x] 1.2 `Makefile`: `zlib/libzcpl2.a`; `.gitignore`; gli altri comandi che compilano l'interprete

## 2. L'archivio
- [x] 2.1 `archivio.h`, `archivio.cpp`: apertura, funzioni di I/O, indice e tabella, ripiego con minizip (D2, D3)
- [x] 2.2 Estrazione con file provvisorio e CRC, nomi pericolosi, date (D7, D8, D10)
- [x] 2.3 Scrittura: file, cartelle, filtri, livelli (D9)

## 3. Il modulo
- [x] 3.1 `zip.Zip`, `Open`, `Close`, costanti, `Name`, `Mode`, `Error`, stati, stampa, rilascio (D4, D5)
- [x] 3.2 `ExtractFile`, `Extract`, `OpenFile`, `Dir`, `Has`, `z[...]`, `for each` (D6)
- [x] 3.3 `CompressFile`, `Compress`, `zip.Crc32` (D9); nome del modulo in `parser.c`; `nativi/zip.cpl`

## 4. verify ed elaborate
- [x] 4.1 Firme, modo e obblighi, `for each`; liste dei moduli nativi (D11)
- [x] 4.2 `elaborate` non esegue senza `--run`

## 5. Prove
- [x] 5.1 `test/zip_mod.cpl`, `test/verifica/`
- [x] 5.2 `zip_test.sh`: scambio di archivi con un altro programma (Python) nei due versi, zip64, in coda a un file, nomi pericolosi con e senza `unsafe`, archivi troncati e alterati a caso con i controlli di memoria
- [x] 5.3 Archivio da 500 MB e 100.000 file: tempo e byte letti per un solo file; confronto con il vecchio cpl
- [x] 5.4 GC a ogni allocazione; callgrind; tutte le suite
- [ ] 5.5 Prova su Windows

## 6. Documentazione
- [x] 6.1 `docs/moduli in cpl2.md`, `docs/verify in cpl2.md`, `docs/elaborazione in cpl2.md`, `cpl2 per LLM`, `AGENTS.md`
