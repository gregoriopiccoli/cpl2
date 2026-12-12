# Tasks

## 1. Preparazione

- [x] 1.1 Salvare il p-code di riferimento: compilare ogni `test/*.cpl` e `test/verifica/*.cpl` con il `compiler` attuale in una directory temporanea (fuori da `test/`). Verifica: un `.pcd` per ogni sorgente che compila

## 2. Pcode

- [x] 2.1 `pcodes.h`/`pcodes.c`: `P_BEGIN` 143, `P_ENDBEGIN` 144, `MAX_PCODE` 144, testi in `initpcodetxt()`. Verifica: `make` ricompila `interpreter`, `compiler`, `asm` senza errori
- [x] 2.2 `interpreter.cpp`: `pcodeBegin`/`pcodeEndBegin` senza azione, `case` in `makePCode()`, fuori da `pcodejump[]`. Verifica: un `.pcd` scritto a mano con `BEGIN x`, `ENDBEGIN` tra due `PRINT` gira senza `pcode not implemented`

## 3. Il blocco nel compilatore

- [x] 3.1 `parser.c`: parola riservata `begin` (`TOK_BEGIN` da `getTokenCodeFromString`), riga in `testiToken[]`, `tracciaBlocchi` (aperto da `begin`, chiuso da `end`). Verifica: `var int begin := 1` dà l'errore di sintassi con l'hint della parola riservata; un `begin` senza `end` dà la nota `'begin' opened here has no matching 'end'`
- [x] 3.2 `cpl2.gram`: `stm ::= begin_stm EOL`, `begin_stm`, `begin_apri` con e senza etichetta (D1): `BEGIN <etichetta>`, `bloccoApri`, chiusura del blocco ed `ENDBEGIN`; rigenerare `cpl2.c`/`cpl2.h`. Verifica: lemon esce con 0 senza conflitti; `./asm` su `begin "ordina"`, `? 1`, `end` mostra `BEGIN ordina`, la `LINE` e il `PRINT`, `ENDBEGIN`
- [x] 3.3 `test/blocco_begin.cpl` + `.out` (nuovo), prima parte: `begin` con e senza etichetta, annidato, in una proc, in un ciclo, `var` del blocco che non esiste dopo l'`end` (in `try`/`catch`: `z name not found`), un nome ridichiarato dopo il blocco. Verifica: `make && ./runtest` passa
- [x] 3.4 `cmp` del p-code dei fixture esistenti con il riferimento di 1.1. Verifica: nessuna differenza

## 4. Contratti del blocco

- [x] 4.1 `parser.c`: pila delle cornici dei contratti (D3). `corpoApri` e `begin_apri` spingono, `contrattiChiudi` e la chiusura del blocco lavorano dalla base della cornice e la tolgono. Verifica: `cmp` del p-code dei fixture esistenti con il riferimento di 1.1 (in particolare `test/contratti.cpl`): nessuna differenza
- [x] 4.2 `testaCorpo` (D2): testa aperta all'EOL di un'istruzione che comincia con `begin`; nuovo testo `'pre' must be at the start of a func, proc, method or begin block`. Verifica: un `pre` a metà di un `begin`, un `post` a livello del modulo e un `pre` a metà corpo di una proc danno il messaggio nuovo con la riga
- [x] 4.3 `old` del blocco (D4): nome nascosto `old.x.<n>` dichiarato nello scope, salvataggio con `BLOCK_VAR_STORE` spostato all'inizio del blocco, prima dei `pre`. Verifica: `./asm` su un blocco con `post c = old.c + 1` mostra `ANY_TYPE`, la lettura di `c`, `BLOCK_VAR_STORE old.c.<n>`, `POP` subito dopo `BEGIN`, e il `POST` prima di `ENDBEGIN`
- [x] 4.4 Fixture, seconda parte: `pre` e `post` soddisfatti e, in `try`/`catch`, violati (con e senza messaggio, condizione non bool), `post` che vede una variabile del blocco, uscita per `raise` che non valuta il `post`, `old` in un blocco eseguito in un ciclo, `old` della funzione e del blocco sullo stesso nome in una proc con un parametro `@`, blocchi annidati con `old` in entrambi. Verifica: `./runtest` passa
- [x] 4.5 `test/blocco_begin_err.cpl` (nuovo, compile-only): in commento, con il messaggio verificato a mano, `pre` a metà di un `begin`, `var int begin`, `begin` senza `end`; aggiornare il commento di `test/contratti_err.cpl` con il messaggio nuovo. Verifica: le prove a mano danno i messaggi scritti e `./runtest` passa
- [x] 4.6 `AGENTS.md`: paragrafo sul blocco `begin` (grammatica, contratti, `old.x.<n>`, pila delle cornici, pcode `BEGIN`/`ENDBEGIN`), paragrafo dei contratti con il messaggio nuovo, conteggio dei pcode (144, implementati 133), "Block scopes" con `begin`. Verifica: rilettura contro le specs

## 5. verify

- [x] 5.1 `verify.cpp`: righe di `effetto()` per `BEGIN`/`ENDBEGIN`; profondità dei blocchi in `passo()`, con `PRE` e `POST` dentro un blocco come obblighi `pre`/`post` (D5). Verifica: `VERIFY_UNITA=1 ./verify` su un caso di prova mostra testa e coda delle funzioni invariate
- [x] 5.2 `dividiInUnita`: testa e primo `POST` della coda calcolati saltando gli intervalli `BEGIN`...`ENDBEGIN`, annidati compresi. Verifica: `VERIFY_UNITA=1` su una funzione con un `begin` con `pre`/`post` nel corpo mostra testa e coda della sola funzione
- [x] 5.3 `test/verifica/blocchi.cpl` + `.ver` (nuovo): gli scenari di `contract-verifier` delle specs (pre del blocco confutato, post del blocco dimostrato con `old`, pre del blocco come ipotesi dopo, blocco nel corpo di una funzione chiamata, post della funzione dopo un blocco con post); i casi confutati in `test/verifica/controesempi.cpl` con il loro `.out`. Verifica: `./verify_test.sh` passa
- [x] 5.4 `AGENTS.md`, sezione `verify`: obblighi dei blocchi `begin`, testa e coda che li escludono, la verifica in linea (non come unità separata). Verifica: rilettura

## 6. Integrazione

- [x] 6.1 `make && ./runtest`, `./repl_test.sh` (con un caso in più: un `begin` lasciato aperto fa aspettare la riga successiva, e `end` lo chiude), `./verify_test.sh`. Verifica: tutti escono con 0
- [x] 6.2 `cmp` finale del p-code dei fixture esistenti con il riferimento di 1.1. Verifica: nessuna differenza; i fixture nuovi sono esclusi
- [x] 6.3 Ogni scenario delle specs della change (`begin-block` e le quattro capability modificate) corrisponde a una riga di fixture, a un caso di `test/verifica/` o a una prova a mano annotata in `_err.cpl`. Verifica: elenco scenario -> riga, controllato

## Workflow follow-up

- Il commit lo fa l'utente.
- Archiviare la change (`openspec archive blocco-begin`) dopo la revisione.
