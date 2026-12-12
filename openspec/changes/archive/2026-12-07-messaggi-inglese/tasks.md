# Tasks

## 1. Interprete

- [x] 1.1 `basetypes.cpp`: `divisione intera per zero` e gli altri letterali italiani secondo la tabella di `design.md`
- [x] 1.2 `interpreter.cpp`: ogni `domain_error`/`out_of_range`/`forErrore` con testo italiano (contenitori, tipi, classi, metodi speciali, accessori, enum, with, for/for each, contratti, raise, ribaltamento, built-in di str/array/dict/date/datetime/clocktime, moduli nativi, this/thismodule)
- [x] 1.3 `interpreter.cpp`: messaggi di `--jit` (`compiler not found`, `compilation of ... failed`, `(nor ...)`), `uso()` e descrizioni di `tabOpzioni`, etichette di `--test`, `print()` di `parametroNominato`
- [x] 1.4 Grep di controllo: nessuna parola italiana nei letterali delle righe non di commento di `interpreter.cpp`/`basetypes.cpp`/`jit.cpp`

## 2. Strumenti

- [x] 2.1 `runtest.c`: esito (`PASSED`, `FAILED`, `runtest: N passed, M failed`), differenze, errori; commenti in italiano invariati
- [x] 2.2 `asm.c`: il messaggio dei due file; `cli.c`: `<value>`; `cli_test.c` se controlla quel testo
- [x] 2.3 `make`

## 3. Test

- [x] 3.1 Rigenerare gli `.out` che cambiano e confrontarli con i vecchi: solo righe di messaggi tradotti, nessun'altra differenza
- [x] 3.2 Commenti delle fixture `_err` con lo stderr atteso (e controllo a mano dei casi non presi)
- [x] 3.3 `make && ./runtest` tutto verde (ora `PASSED`); `cc -g -O2 cli_test.c -o cli_test && ./cli_test`
- [x] 3.4 Confronto spec/codice: per gli scenari dei delta con un messaggio esatto, il messaggio prodotto coincide

## 4. Documentazione

- [x] 4.1 `AGENTS.md`: i messaggi citati in italiano passano alla forma inglese; togliere "the error messages around it stay in Italian" e dire che tutti i messaggi sono in inglese (commenti in italiano)
