# Tasks

## 1. Misura di riferimento

- [x] 1.1 `Ir` callgrind di `fib(22)`, del ciclo di metodi e di un programma vuoto, prima di toccare il codice

## 2. Compilatore

- [x] 2.1 `pcodes.h`/`pcodes.c`: `ENDTRY` 133, `ENDCATCH` 134, `FINALLY` 135, `ENDFINALLY` 136, `MAX_PCODE` 136
- [x] 2.2 `cpl2.gram`: etichette e p-code di D1 (`TRY "Lc Lf"`, `CATCH "e Ln"`, `ENDTRY`, `ENDCATCH`, `FINALLY`, `ENDFINALLY`), variabile del catch nello scope, `raise(e, msg)`; rigenerare `cpl2.c`/`cpl2.h` (lemon exit 0, nessun conflitto)
- [x] 2.3 `parser.c`: `'try' needs a catch or a finally`, `'raise' without a value outside a catch` (posizionati, contati)
- [x] 2.4 Verificare con `./asm` il p-code di try/catch/finally annidati

## 3. Interprete

- [x] 3.1 `erroreObj`, `theErrorType` (in `theBuiltIn` come `error`), `eccezioneCpl`, metodi nativi `Value`/`Message`/`Module`/`Line`
- [x] 3.2 `TRY` con il corpo e i catch in un `ciclo()` annidato dentro un try C++ (D2: la pila dei gestori con la ripresa in `run()` costava istruzioni per chiamata, scartata)
- [x] 3.3 `TRY`, `ENDTRY`, `CATCH` (con `contextObj::ridichiara`), `ENDCATCH`, `FINALLY`, `ENDFINALLY`, `RAISE 0/1/2` e `case` in `makePCode()`
- [x] 3.4 `makeProcOrFunc`: il nome di `CATCH` nel layout del frame
- [x] 3.5 `main`: un `eccezioneCpl` non preso si stampa con la posizione del suo `error`

## 4. Verifica

- [x] 4.1 `test/eccezioni.cpl`/`.out`: scenari della spec (errore a runtime preso, chiamate annidate, scelta del catch, classi derivate, catch nel ciclo con lo stesso nome, finally in tutti i casi, rilancio, `Value`/`Message`/`Module`/`Line`, `is`, try annidati, try in func e metodi, for/for each interrotti dentro un try)
- [x] 4.2 `test/eccezioni_err.cpl` (compile-only): eccezioni non prese nei commenti, verificate a mano (stderr, exit 1)
- [x] 4.3 Errori di compilazione verificati a mano: try vuoto, raise nudo fuori da un catch
- [x] 4.4 valgrind e stress test con il GC (`-g`): molte eccezioni lanciate e prese in un ciclo
- [x] 4.5 Callgrind dopo: nessuna crescita per chiamata rispetto a 1.1
- [x] 4.6 `make && ./runtest` tutto verde
- [x] 4.7 `AGENTS.md`: pcode implementati (117 -> 124 su 136), `try`/`catch`/`raise` fuori dall'elenco dei non implementati, paragrafo sulle eccezioni
