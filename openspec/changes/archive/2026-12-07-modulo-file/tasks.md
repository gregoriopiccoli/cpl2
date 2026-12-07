# Tasks

## 1. Interprete

- [x] 1.1 `fileType` (tipo foglia chiamabile, `theFileType`, rilascio in `releaseSysObjs`) e `fileObj` (`FILE*`, nome, modo, stampa, distruttore che chiude, `load`/`store`/`nomeTipoMetodi`)
- [x] 1.2 Macro `BI_SELF_File`, `BI_RIT_File`; funzione di apertura condivisa (validazione del modo, modo binario)
- [x] 1.3 `NATIVE_METHODS(File)`: `Open`, `Close`, `Read`, `ReadAll`, `Write`, `WriteLine`, `Eof` con i messaggi della spec
- [x] 1.4 `NATIVE_MODULE(file)`: `Open` (File o nil), `Exist`, `Size`, e il nome `File` nel registro
- [x] 1.5 `runtest.c`: l'interprete di un test completo gira con la directory temporanea come directory corrente (percorso assoluto di `interpreter`); nessun file scritto nel repository

## 2. Test

- [x] 2.1 `test/file_mod.cpl` + `.out`: costruzione, tipo e stampa, `Open` metodo e funzione, scrittura/accodamento, lettura a righe con `\r\n` e ultima riga senza `\n`, file vuoto, `ReadAll` dopo `Read`, doppia `Close`, riapertura, `Exist`/`Size` (file, assente, directory), `Dict`; errori in `try`: modo non valido, file assente, gia' aperto, lettura in scrittura, scrittura in lettura, oltre la fine, costruttore con argomenti, `--typecheck` con un altro valore
- [x] 2.2 File dimenticato aperto: due programmi (a mano o con un modulo importato) che verificano la chiusura dal GC a fine programma
- [x] 2.3 `make && ./runtest`, callgrind di `fib(22)` invariato

## 3. Documentazione

- [x] 3.1 `AGENTS.md`: paragrafo sul modulo `file` vicino a quello di `time`
