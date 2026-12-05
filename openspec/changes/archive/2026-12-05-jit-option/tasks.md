# Tasks

## 1. jit.cpp e il suo test

- [x] 1.1 Scrivere `jit.cpp` con `jitPercorsoProgramma`, `jitPrepara`, `jitCompilatore(argv0)` e il lancio con `std::system` (design D1-D3): libreria standard per tutto, rami `_WIN32` solo per `compiler.exe`, quotatura del comando e lettura del codice d'uscita; verificare con `c++ -std=c++17 -fsyntax-only -x c++ jit.cpp` e con `grep -n '_WIN32' jit.cpp` che i rami siano solo quelli
- [x] 1.2 Scrivere `jit_test.cpp` standalone (come `cli_test.c`): in una directory temporanea con `std::filesystem`, i casi pronto (pcd più recente), compilato (cpl più recente, pcd assente), date uguali, mancano, compilatore assente, compilazione fallita (con un compilatore finto che esce con 1), percorso con spazi, e `jitPercorsoProgramma` su `fib`, `fib.pcd`, `fib.cpl`, `fib.txt`, `dir.d/fib`; verificare con `c++ -std=c++17 -g -O2 jit_test.cpp -o jit_test && ./jit_test`
- [x] 1.3 Preparare per l'utente le istruzioni di verifica su Windows (in `AGENTS.md`, sezione `--jit`): comandi MinGW-w64 per ricompilare `interpreter.exe`, `compiler.exe` e `jit_test.exe`, e gli scenari da provare (`--jit fib`, `fib.cpl`, percorso con spazi, separatore `\`, compilatore mancante); verificare rileggendo che i comandi usino solo file del repository

## 2. Integrazione nell'interprete

- [x] 2.1 Aggiungere `{"jit",0,NULL,"ricompila i .cpl piu' recenti del loro .pcd",CLI_OPZIONE,&jitOpzione}` a `tabOpzioni` (`N_OPT` 6) con il reset in `main`, e includere `jit.cpp`; verificare con `make`, `./interpreter --help` (elenca `--jit`) e `./interpreter -j x` (opzione sconosciuta, exit 1)
- [x] 2.2 In `sys::caricaModulo` il controllo con `jitVerificati` e i messaggi (design D4, D5); in `main` `jitPercorsoProgramma` al posto di `pcodePathFor` con `--jit`, `argv[0]` passato a `jitCompilatore`, e la preparazione del programma principale prima di `benchPcd`; verificare con `make && ./runtest` (nessun cambiamento senza `--jit`)
- [x] 2.3 Verificare a mano in una directory di appoggio, con l'interprete e il compilatore copiati in `bin/`, ogni scenario della spec `jit-compilation`: sorgente modificato, pcd aggiornato (nessuna compilazione: controllare la data del `.pcd`), pcd assente, modulo importato modificato, senza `--jit`, `import time`, `fib.cpl`, `fib.txt`, `manca`, compilatore assente (interprete copiato da solo), errore di sintassi nel programma e in un modulo, compilazione silenziosa, `-b --jit`, percorso con spazi

## 3. Documentazione

- [x] 3.1 In `AGENTS.md` documentare `--jit` (regola, nomi accettati, compilatore accanto all'interprete, messaggi, verifica una volta per processo, Windows solo per questo codice), `jit.cpp` nel "Wiring" e `jit_test.cpp` accanto a `cli_test.c`; verificare con `grep -n 'jit' AGENTS.md`

## Workflow follow-up

- Archiviare la change creando la spec `jit-compilation`.
