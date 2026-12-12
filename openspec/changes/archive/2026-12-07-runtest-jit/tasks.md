# Tasks

## 1. runtest

- [x] 1.1 `runtest.c`: la copia nella directory di appoggio prende solo i `.cpl` (D1)
- [x] 1.2 `runtest.c`: il comando `./interpreter --typecheck --jit` (D2); aggiornare i commenti (testa del file, `eseguiTest`)

## 2. Verifica

- [x] 2.1 `make && ./runtest` tutto verde
- [x] 2.2 Copia dell'albero senza `.pcd` in `test/`: tutto verde (prima: 4 falliti)
- [x] 2.3 Copia con un `test/q1.pcd` compilato da un altro sorgente: tutto verde, il `.pcd` ignorato
- [x] 2.4 Un modulo che non compila: l'importatore fallisce con "esecuzione fallita", la diagnostica su stderr

## 3. Documentazione

- [x] 3.1 `AGENTS.md`: sezione Tests (comando `--typecheck --jit`, solo `.cpl` copiati, i moduli importati compilati da `--jit` qualunque sia il nome) e la nota su `time_imp` (il `.out` vuoto non serve piu' all'ordine)
