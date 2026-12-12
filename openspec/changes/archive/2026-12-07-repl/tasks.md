# Tasks

## 1. Compilatore

- [x] 1.1 `parser.c`: riga `repl` in `tabOpzioni` (senza grafia corta), variabile `replOpzione`
- [x] 1.2 `erroreSintassi`: con `--repl`, fine dell'input, nessun errore precedente e blocchi o parentesi aperti -> `incompleto`, nessuna stampa, nessun conteggio
- [x] 1.3 `main` del compilatore: con `--repl` codice 0/1/2; senza, numero di errori come oggi
- [x] 1.4 Verificare: `.pcd` delle fixture identici con e senza `--repl`; `if true`, `? (1 +` -> 2 senza stderr; `var int y = 3` -> 1 con l'errore

## 2. Interprete

- [x] 2.1 `jit.cpp`: `jitCompilaPezzo(compilatore, cpl, pcd)` (redirezioni, quotatura, codice di uscita portabili)
- [x] 2.2 `interpreter.cpp`: estrarre `riportaErrore` da `main` (azzera `thePosizioneErrore`)
- [x] 2.3 `tabOpzioni`: `interactive`/`-i`; `main`: zero o un percorso con `-i`, `-i` con `-b` -> `-i and -b cannot be combined` + uso, codice 1; compilatore mancante -> `jit: compiler not found: ...`, codice 1
- [x] 2.4 La sessione: modulo `stdin` o quello di `prog` (anche dopo un errore), directory temporanea, lettura per righe con prompt solo su terminale (`isatty`/`_isatty`), compilazione a ogni riga, esecuzione nel contesto del modulo, programmi dei pezzi tenuti fino alla fine, `currentDir` per gli `import`, pezzo incompleto a fine input compilato senza `--repl`, codice 0; report `--gc` alla fine
- [x] 2.5 callgrind: `fib(22)` e un ciclo di metodi eseguiti senza `-i`, `Ir` invariati

## 3. Test

- [x] 3.1 `repl_test.sh` (a parte, non nel Makefile): ogni scenario di `interactive-session` e di `-i` in `interpreter-cli` con input da file, confronto di stdout, stderr e codice di uscita
- [x] 3.2 `make && ./runtest`: tutto verde (nessuna fixture cambia)

## 4. Documentazione

- [x] 4.1 `AGENTS.md`: `-i` nella sezione "Running a program", `--repl` nella sezione del compilatore (la tabella opzioni non e' piu' vuota), `repl_test.sh` fra i test a parte
