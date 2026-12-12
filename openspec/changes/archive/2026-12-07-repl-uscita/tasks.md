# Tasks

## 1. Sessione

- [x] 1.1 `sessione()`: a pezzo vuoto, una riga che inizia con `:` (spazi ai lati ammessi) e' un comando: `:quit` esce con 0, altro -> `unknown session command: <comando>`
- [x] 1.2 Benvenuto su stderr solo su terminale (`Ctrl-D`, `Ctrl-Z` su Windows)
- [x] 1.3 POSIX: gestore di SIGINT con `sigaction` senza `SA_RESTART`, fase lettura/compilazione/esecuzione, pulizia con `unlink`/`rmdir` e `_exit(130)` in esecuzione; ripristino del gestore precedente alla fine
- [x] 1.4 `jit.cpp`: `jitCompilaPezzo` restituisce -2 per un compilatore terminato da un segnale; la sessione scarta il pezzo
- [x] 1.5 Windows: `signal(SIGINT)` che pulisce ed esce con 130

## 2. Test

- [x] 2.1 `repl_test.sh`: `:quit` (con spazi), comando sconosciuto, `:` dentro un pezzo, Ctrl-C su un `while true` (codice 130, directory rimossa), benvenuto assente senza terminale
- [x] 2.2 Ctrl-C al prompt con `script` e `\x03` (o a mano), benvenuto su terminale
- [x] 2.3 `make && ./runtest` e callgrind di `fib(22)` senza `-i` invariato

## 3. Documentazione

- [x] 3.1 `AGENTS.md`: il paragrafo della sessione (`:quit`, comandi, Ctrl-C, benvenuto)
