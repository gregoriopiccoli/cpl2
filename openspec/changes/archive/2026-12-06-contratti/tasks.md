# Tasks

## 1. Misura di riferimento

- [x] 1.1 `Ir` callgrind di `fib(22)`, del ciclo di metodi e di un programma vuoto (costo fisso), prima di toccare il codice

## 2. Compilatore

- [x] 2.1 Lessico: `assume` riservata (`TOK_ASSUME`, `testiToken[]`, suggerimento sulle parole riservate); `require`/`ensure` tolti
- [x] 2.2 `cpl2.gram`: `corpo_eol` (inizio del corpo), `post_apri`; testa del corpo controllata sui token in `passaToken` (`testaCorpo`, ripiego di D1: le righe vuote sono `stm ::= EOL` e una regola di testa va in conflitto); `assume_stm`; `ref ::= OLD DOT ID`; tolti `require_stm`/`ensure_stm`; rigenerare `cpl2.c`/`cpl2.h` (lemon exit 0, nessun conflitto)
- [x] 2.3 `parser.c`: intervalli dei `post` (`post_apri`), spostamento prima di `ENDPROC`/`ENDFUNC` con `emit_rotate` (D2)
- [x] 2.4 `parser.c`: `old.x` (`inPost`, nomi nascosti `old.x` nello scope, blocco dei salvataggi spostato dopo `ENDPARM`, errore fuori dal `post`) (D3)
- [x] 2.5 `pcodes.h`/`pcodes.c`: `ASSUME` 132, `MAX_PCODE` 132
- [x] 2.6 Verificare con `./asm` il p-code di una func con `pre`, più `post`, `old` e righe vuote in testa

## 3. Interprete

- [x] 3.1 `PRE`/`POST`/`ASSUME` come `pcodeAssert` con etichetta (D4) e `case` in `makePCode()`
- [x] 3.2 `LOAD_RESULT`: `obj::leggiRisultato()` virtuale (accanto a `store_result` in `cplobject.h`), ridefinito in `funcVars` (D5)

## 4. Verifica

- [x] 4.1 `test/contratti.cpl`/`.out`: pre/post soddisfatti, `old` (modulo, parametro, referenza, campo), `result` nel corpo e nel `post`, `assume` vera, metodi, riga vuota e commento in testa, `require`/`ensure` come nomi
- [x] 4.2 `test/contratti_err.cpl` (compile-only): violazioni di `pre`/`post`/`assume`, condizione non bool, `result` in una proc, nei commenti, verificate a mano
- [x] 4.3 Errori di compilazione verificati a mano: `pre`/`post` a metà corpo e a livello di modulo, `old` fuori dal `post`, `assume` come nome
- [x] 4.4 `test/test_stm1.cpl`: `pre`/`post` del modulo spostati in una proc; compila
- [x] 4.5 Callgrind dopo: nessuna crescita per chiamata rispetto a 1.1
- [x] 4.6 `make && ./runtest` tutto verde
- [x] 4.7 `AGENTS.md`: pcode implementati (113 -> 117 su 132), elenco dei non implementati (`pre`/`post`, `LOAD_RESULT` escono; `OLD` non più emesso), paragrafo sui contratti
