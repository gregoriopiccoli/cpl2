# Tasks

## 1. Preparazione

- [x] 1.1 Salvare il p-code di riferimento di `test/*.cpl` e `test/verifica/*.cpl` in una directory temporanea, e misurare con callgrind gli `Ir` di `fib(22)` e di un ciclo di chiamate di metodo. Verifica: un `.pcd` per ogni sorgente che compila, i due numeri annotati

## 2. Compilatore

- [x] 2.1 `parser.c`: nome della classe e flag "ha basi" nello scope di classe (`classname`, `classinherit`), nome del metodo nello scope di funzione (`procname`/`funcname`), flag per gli inizializzatori di attributo (D2). Verifica: compila senza warning
- [x] 2.2 `emitInherited()` con i due errori e `LOAD_INHERITED "C m"`; azione di `ref ::= INHERITED` in `cpl2.gram`, `cpl2.c` rigenerato. Verifica: lemon esce con 0; `./asm q.pcd` mostra `LOAD_INHERITED derivata p`; i due errori sulle prove a mano; `cmp` dei fixture esistenti: nessuna differenza

## 3. Interprete

- [x] 3.1 `pcodeLoadInherited` (operando di due nomi) in `pcodeinterp.h` e `makePCode`; `inheritedObj` con `call`, `callPerNome`, `load`, `store`, `trace`, `print` e `cercaNelleBasi` (D3). Verifica: `./interpreter q` stampa `p in derivata i:10` e `p di base i:11`
- [x] 3.2 Callgrind come in 1.1. Verifica: stessi `Ir` per chiamata su `fib(22)` e sul ciclo di metodi

## 4. verify

- [x] 4.1 `verify.cpp`: riga di `LOAD_INHERITED` in `effetto()`. Verifica: `verify --all` su un metodo con `inherited` non riporta `unsupported`; `./verify_test.sh` passa

## 5. Test

- [x] 5.1 `test/inherited.cpl` + `.out` (nuovo), con `test/inherited_mod.cpl` (base importata, `.out` vuoto): gli scenari di `inherited-call`, cioè `q.cpl`, func con risultato, `Init`, argomenti per nome, `inherited.m()`, tre livelli senza ricorsione, metodo del nonno, base importata, lo stesso metodo arrivato per due strade; in fondo, in `try`/`catch`, i tre errori a runtime. Verifica: `make && ./runtest` passa
- [x] 5.2 `test/inherited_err.cpl` (nuovo, compile-only): i due errori di compilazione in commento, verificati a mano, e un caso non catturato con lo stderr atteso. Verifica: `./runtest` passa
- [x] 5.3 `test/verifica/`: un caso con `inherited` nel `.ver` esistente o nuovo. Verifica: `./verify_test.sh` passa

## 6. Documentazione

- [x] 6.1 `AGENTS.md`: paragrafo su `inherited`; togliere `inherited` dalla lista dei pcode non implementati e aggiornare il conteggio (134 su 144). Verifica: rilettura contro le specs
- [x] 6.2 `purelexical.cpl` §13.6 e `classi.cpl` 7.3: riferimento alla change. Verifica: `./compiler` su entrambi esce con 0

## 7. Integrazione

- [x] 7.1 `make && ./runtest`, `./repl_test.sh`, `./verify_test.sh`. Verifica: tutti escono con 0
- [x] 7.2 `cmp` finale del p-code dei fixture esistenti con il riferimento di 1.1. Verifica: nessuna differenza
- [x] 7.3 Ogni scenario delle specs ha una riga di fixture o una prova a mano annotata. Verifica: elenco scenario -> riga, controllato

## Workflow follow-up

- Il commit lo fa l'utente.
- Archiviare la change (`openspec archive chiamata-ereditata`) dopo la revisione.
