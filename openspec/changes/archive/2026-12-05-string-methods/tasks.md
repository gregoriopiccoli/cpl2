# Tasks

## 1. Registro dei metodi e metodo legato

- [x] 1.1 In `interpreter.cpp` aggiungere `NATIVE_METHODS(<tipo>)`/`END_NATIVE_METHODS`, il registro `metodiNativi()` e la registrazione da `END_BUILTIN` (design D1), il corpo con `self` per i metodi (D2) e `RETURN_STR`; verificare con `make` (nessun warning nuovo) e `./runtest` (70 superati, nessun cambiamento)
- [x] 1.2 Aggiungere `metodoLegato` (call, callPerNome, print, trace) e in `strObj` gli override di `load`/`store` con gli errori di D4 (dichiarazioni in `basetypes.h`), le tabelle bloccate e sbloccate in `releaseSysObjs`; verificare con un metodo di prova `Len` su una variabile: `? s.Len()`, `? s.Len`, `? s.Pippo()`, `s.Len := 1`, `var any f := s.Len` + `? f()`, e `-g` (nessun oggetto bloccato a fine processo)

## 2. Metodi di str

- [x] 2.1 Scrivere le funzioni UTF-8 (validazione, conteggio, offset del carattere k) e la conversione Latin-1 (D5, D6), commenti in italiano
- [x] 2.2 Scrivere `Left`, `Right`, `Substr`, `Len`, `Upper`, `Lower`, `Trim`, `At`, `RAt` in `NATIVE_METHODS(str)`, con gli errori sui negativi e sull'UTF-8 non valido; portare a caratteri le funzioni libere `At`/`RAt` con lo stesso codice; verificare a mano ogni scenario di `string-methods` e di `builtin-functions` su variabili

## 3. Ricevente letterale

- [x] 3.1 In `cpl2.gram` aggiungere `ref ::= STR_CONST DOT ID` e `ref ::= LPAR expr RPAR DOT ID` (D7), rigenerare `cpl2.c`/`cpl2.h` con `lemon` (exit 0, nessun conflitto); verificare con `make` (nessun pcode nuovo, quindi `asm` non va ricompilato), `./asm` su `? "pippo".Left(3)` (`STR_CONST pippo`, `LOADX Left`, `INT_CONST 3`, `CALL 1`) e `? (a+b).Right(3)`

## 4. Fixture e documentazione

- [x] 4.1 Creare `test/str_methods.cpl` + `.out` (ogni scenario che stampa, con letterali, variabili, accenti, parametri per nome, metodo come valore, catene) e `test/str_methods_err.cpl` compile-only con i casi d'errore in commento; aggiungere a `test/at.cpl`/`.out` i casi `At`/`RAt` su `"città casa"`; verificare con `make && ./runtest` e lanciando a mano ogni riga d'errore con `./interpreter -c`
- [x] 4.2 In `AGENTS.md` documentare il registro dei metodi (`NATIVE_METHODS`, `self`, metodo legato, errori, nota su D3), i metodi di `str` (UTF-8, Latin-1, bordi), il ricevente letterale e `At`/`RAt` a caratteri; verificare con `grep -n 'NATIVE_METHODS\|Substr' AGENTS.md`

## Workflow follow-up

- Archiviare la change creando le spec `builtin-methods` e `string-methods` e sincronizzando i requisiti modificati in `openspec/specs/builtin-functions/spec.md`.
