# Tasks

## 1. Preparazione

- [x] 1.1 Salvare il p-code di riferimento: compilare ogni `test/*.cpl` e `test/verifica/*.cpl` con il `compiler` attuale in una directory temporanea (fuori da `test/`). Verifica: un `.pcd` per ogni sorgente che compila
- [x] 1.2 Prova della grammatica (D1): aggiungere a `cpl2.gram` le regole di `switch type` con azioni vuote e rigenerare con `lemon`. Verifica: lemon esce con 0 senza conflitti; un sorgente di prova con `case` di tipo `int!`, `int|str`, `array[int]`, `int with this > 0`, una classe, `modulo.Tipo`, una firma, `nil`, e liste con la virgola compila; `switch type v` con `case 1` e `switch v` con `case int` danno errore di sintassi

## 2. Pcode e interprete

- [x] 2.1 `pcodes.h`/`pcodes.c`: `P_CASE_TYPE` con il primo numero libero (D2), `MAX_PCODE`, testo in `initpcodetxt()`. Verifica: `make` ricompila `interpreter`, `compiler`, `asm`
- [x] 2.2 `interpreter.cpp`: `pcodeCaseType` (controllo "è un tipo" con `comeTipo()` e `theNil`, messaggio `switch type: <valore> is not a type`, poi `staIn` con `regolaIs` e l'interprete corrente, salto se appartiene), `case` in `makePCode()`, fuori da `pcodejump[]`. Verifica: un `.pcd` scritto a mano con selettore `5`, `INT_TYPE`, `CASE_TYPE` salta alla label

## 3. Compilatore e test

- [x] 3.1 `cpl2.gram`: azioni di D1 (stesse etichette, `GOTO`, `POP` e blocchi dello `switch` per valore; `case_tipo` emette `CASE_TYPE` o `NIL` + `CASE`); rigenerare `cpl2.c`/`cpl2.h`. Verifica: `./asm` su `switch type v`, `case int, nil`, `? 1`, `end` mostra `INT_TYPE`, `CASE_TYPE <n>`, `NIL`, `CASE <n>`; `cmp` del p-code dei fixture esistenti con il riferimento: nessuna differenza
- [x] 3.2 `test/switch_type.cpl` + `.out` (nuovo): unione `int|str` su più valori in un ciclo, primo `case` che corrisponde, più tipi in un `case`, selettore valutato una volta, `else` e nessuna corrispondenza, `nil` che non è `int` e `case nil`, classe derivata e conforme, tipo `with`, array aperto e marcato, enum, `switch type` annidati, stesso nome di variabile in due rami; in fondo, in `try`/`catch`, `case t` con `t` che vale `3` (`switch type: 3 is not a type`, riga del `case`) e lo stesso `switch` che non arriva a quel `case`. Verifica: `make && ./runtest` passa
- [x] 3.3 `test/switch_type_err.cpl` (nuovo, compile-only): in commento, con il messaggio verificato a mano, `case 1` in uno `switch type` e `case int` in uno `switch`. Verifica: le prove a mano danno l'errore di sintassi e `./runtest` passa
- [x] 3.4 `AGENTS.md`: paragrafo su `switch type` dopo quello dello `switch` (grammatica, `CASE_TYPE`, regole di `is`, `case nil`, messaggio), conteggio dei pcode in "Don't assume a construct runs" e nella lista dei pcode. Verifica: rilettura contro le specs

## 4. verify

- [x] 4.1 `verify.cpp` (D3): `CASE_TYPE` in `eSalto` e in `effetto()`; in `passo()` il salto con la condizione di `IS`, estratta in una funzione condivisa con `P_IS`. Verifica: `./verify` su un sorgente con `switch type` non si ferma con `unsupported`
- [x] 4.2 `test/verifica/switch_type.cpl` + `.ver` (nuovo): il ramo `case int` di un `int|bool` (operando `proved`), un `case str` (percorso approssimato, nessun errore). Verifica: `./verify_test.sh` passa
- [x] 4.3 `AGENTS.md`, sezione `verify`: `CASE_TYPE` modellato come `IS`. Verifica: rilettura

## 5. Integrazione

- [x] 5.1 `make && ./runtest`, `./repl_test.sh`, `./verify_test.sh`. Verifica: tutti escono con 0
- [x] 5.2 `cmp` finale del p-code dei fixture esistenti con il riferimento di 1.1. Verifica: nessuna differenza
- [x] 5.3 Ogni scenario delle specs della change corrisponde a una riga di fixture, a un caso di `test/verifica/` o a una prova a mano annotata in `_err.cpl`. Verifica: elenco scenario -> riga, controllato

## Workflow follow-up

- Il commit lo fa l'utente.
- Archiviare la change (`openspec archive switch-type`) dopo la revisione.
