# Tasks

## 1. Caricamento del programma principale

- [x] 1.1 In `interpreter.cpp` dividere `sys::loadModule` in `loadModule(name)` (cache, nativo, derivazione) e `caricaModulo(name, path)` (design D1); verificare con `make && ./runtest` che gli import funzionino come prima (tutti i test passano)
- [x] 1.2 Sostituire `extractModName` con `nomeModulo` (nome di base senza la parte dall'ultimo punto) e far chiamare a `runModule` direttamente `caricaModulo(nomeModulo(fn), fn)` (design D2); verificare con `make && ./runtest`
- [x] 1.3 Verificare a mano in una directory di appoggio gli scenari: `./interpreter x.cpl` (non è un p-code), `./interpreter y.txt` assente (`cannot open p-code file: y.txt`, exit 1), `./interpreter x.pc` (esegue), `./interpreter time.pcd` (stampa `sono il file`), `./interpreter dir/prog.pcd` con `? thismodule` (`<module prog>`), `./interpreter -c pp.pc` con errore di tipo (`pp:2: ...`), `./interpreter -b x` (misura `x.pcd`), e i casi di prima che non devono cambiare (`fib`, `dir.d/x`, `./x`, `test/simple_class`)

## 2. Test e documentazione

- [x] 2.1 Nuovo test completo `test/nome_modulo.cpl`/`.out` che stampa `? thismodule` (`<module nome_modulo>`), e un errore runtime che verifica il prefisso `nome_modulo:` resta da provare a mano; verificare con `./runtest`
- [x] 2.2 In `AGENTS.md` correggere il blocco che indica `runPcd`/`benchPcd` come le funzioni dietro `./interpreter mio.pcd` (ora `runModule` -> `caricaModulo`), descrivere il nome di modulo del programma principale e il caso limite del programma chiamato come un modulo nativo; verificare con `grep -n 'runPcd\|extractModName' AGENTS.md`

## Workflow follow-up

- Archiviare la change sincronizzando `interpreter-cli`, poi riprendere la change `--jit`.
