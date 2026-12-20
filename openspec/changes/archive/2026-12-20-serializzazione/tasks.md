# Tasks

## 1. File e MemFile

- [x] 1.1 Riscrivere `fileObj` come interfaccia con il file su disco come prima implementazione e riscrivere i metodi di `NATIVE_METHODS(File)` su di essa; verifica: `./runtest` passa con `test/file_mod.out` invariato
- [x] 1.2 Aggiungere il file in memoria, `memFileType` e `file.MemFile` nel modulo, con `SetText`/`Text`, `Open`/`Close` in memoria e la stampa `<MemFile rw>`/`<MemFile <nome> <modo>>`/`<MemFile closed>`; verifica: gli scenari di `file-module` in una nuova fixture `test/memfile.cpl`
- [x] 1.3 Rendere `MemFile` sottotipo di `File` (`contieneValore`, `accettaSottotipo`, ricerca dei metodi, `Dict`); verifica: `-c` con un parametro `file.File`, `is`, `switch type` nella fixture, e un `File` che non e' un `MemFile`

## 2. Salvataggio

- [x] 2.1 Il serializzatore dei valori semplici (nil, bool, int, float con i speciali, stringhe con `\n` `\r` `\\`, date, datetime, clocktime) e `File.Save`; verifica: fixture `test/serializzazione.cpl` che legge il testo scritto con `ReadAll` / `Text()`
- [x] 2.2 Array, dizionari (chiavi ordinate), tuple (`|>`/`>|`), vuoti su una riga, istanze (`i m.C`, `nome=valore` in ordine, `I`); verifica: le righe attese nella fixture
- [x] 2.3 La numerazione e `O<n>` per istanze e contenitori, cicli compresi; verifica: array condiviso e ciclico nella fixture
- [x] 2.4 `enumType` che ricorda modulo e classe (pcode `ENUM`) e la forma `e m.colore.rosso`; verifica: enum di modulo e di classe nella fixture
- [x] 2.5 Gli errori `Save: cannot serialize <v> at <percorso>` (funzioni, classi, tipi, moduli, errori, file, istanze di classi generiche) e `Save: the file is not open for writing`; verifica: casi in `try` in fondo alla fixture

## 3. Lettura

- [x] 3.1 Il lettore dei valori semplici e dei contenitori, con la riga per gli errori e `Retrieve: end of file` / `not open for reading`; verifica: giro `Save` -> `Retrieve` di ogni valore della fixture, uguale all'originale
- [x] 3.2 I riferimenti `O<n>` in lettura (numero alla creazione, `lockgc_ptr` fino alla fine); verifica: condivisione e ciclo ricostruiti nella fixture, ed esecuzione con `--gc` senza oggetti bloccati in uscita
- [x] 3.3 Le istanze: modulo caricato come un `import` relativo al chiamante, classe cercata nel modulo, niente `Init`, inizializzatori, assegnazione con le regole di uno store, const con congelamento, attributi guardati senza controllo, errore sull'attributo sconosciuto, invarianti alla fine; verifica: un modulo `test/serializzazione_mod.cpl` (con `.out` vuoto) e i casi in `try` nella fixture
- [x] 3.4 Gli errori di formato `Retrieve: <file>:<riga>: ...` (riga non valida, `O<n>` sconosciuto, numero fuori da `int`, data non valida, contenitore non chiuso, classe o modulo mancante); verifica: testi scritti con `SetText` in `try` nella fixture
- [x] 3.5 Il caso non prendibile in una fixture solo-compilazione `test/serializzazione_err.cpl` con lo stderr atteso in un commento; verifica: a mano, exit 1

## 4. Costo, documentazione, controllo finale

- [x] 4.1 Callgrind su `fib(22)` e sul ciclo di metodi prima e dopo; verifica: differenza solo all'avvio
- [x] 4.2 Manuale: `docs/moduli in cpl2.md` (il modulo `file`: `MemFile`, `Save`, `Retrieve`) e una sezione sulla serializzazione con esempi eseguiti, il rischio delle classi del programma principale e la compatibilita' con `cpl`; aggiornare `serialization.cpl` (stato al giorno dell'implementazione); verifica: gli esempi danno l'output scritto
- [x] 4.3 `AGENTS.md` e `todo.md`; verifica: rilettura
- [x] 4.4 `make && ./runtest`, `./verify_test.sh`, `./repl_test.sh`; verifica: tutti passati
- [x] 4.5 `openspec validate serializzazione --strict`; verifica: valida
