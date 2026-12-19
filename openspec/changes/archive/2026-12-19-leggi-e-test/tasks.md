# Tasks

## 1. Pcode e parole riservate

- [x] 1.1 `pcodes.h`/`pcodes.c`: `P_TEST` 155, `P_TEST_SEP` 156, `P_IMPLEMENTS_FUNC` 157, `MAX_PCODE` 157; `make` ricostruisce compiler, interpreter e asm senza errori
- [x] 1.2 `parser.c`: `law` e `test` parole riservate (`getTokenCodeFromString`, `testiToken[]`); `var int law := 1` e' un errore di sintassi con `reserved word 'law'`

## 2. Conformita' delle funzioni (`<f>`)

- [x] 2.1 Grammatica e compilatore: su una func/proc `<f>` non emette piu' `IMPLEMENTS` nel corpo ma, dopo `ENDFUNC`/`ENDPROC`/`ABSTRACT`, `LINE <riga della firma>`, il p-code dei tipi e `IMPLEMENTS_FUNC "<n> <nome>"`; le classi emettono lo stesso p-code di prima (fixture tutte byte-identiche fuori dai casi con `<f>` su una funzione); verificato con `./asm`
- [x] 2.2 Interprete: `procObj::astratto` (da `makeProcOrFunc` su `ABSTRACT`), `procObj::implementa`, `pcodeImplementsFunc` con i tre errori della spec `function-conformance`; implementazioni che passano in `test/leggi.cpl`, errori della dichiarazione in `test/leggi_err.cpl` (non vanno in un `try`: una func non si dichiara in un try); `./runtest` passa
- [x] 2.3 `verify`: `IMPLEMENTS_FUNC` toglie i tipi dallo stack senza effetti; `test/verifica/` con un caso, `./verify_test.sh` passa

## 3. Leggi

- [x] 3.1 Grammatica: `law ID DOT ID ( parametri ) espressione` e la forma con corpo (`EOL`, istruzioni, `post`, `end`), senza conflitti lemon; `cpl2.c`/`cpl2.h` rigenerati
- [x] 3.2 Compilatore: la func nascosta `law.<s>.<n>` (soggetto primo parametro `any`, risultato `any`), forma corta pura (`PURE`, `P`), forma con corpo con cornice dei contratti e `result := true`, almeno un `post`; parametri senza `@`, `...`, `*`, default; controlli a fine sorgente (soggetto func/proc/classe del modulo, legge ripetuta); lo scanner apre il blocco `law` solo per la forma con corpo; verificato con `./asm` e con i casi di `test/leggi_err.cpl`
- [x] 3.3 `verify`: le unita' `law.*` non si verificano; un modulo con leggi non da' `unsupported`; `./verify_test.sh` passa

## 4. Test

- [x] 4.1 Grammatica e compilatore: `test <f> for each [campioni]`, `test <f>(argomenti)`, `test <f>(argomenti) = valore`, con `TEST` inserito in testa e `TEST_SEP` dopo ogni pezzo; verificato con `./asm`
- [x] 4.2 Interprete: opzione `--laws`/`-l` (incompatibile con `-b` e `-i`), `pcodeTest`/`pcodeTestSep`: salto senza opzione o fuori dal programma principale; leggi del soggetto (astratta implementata, `<a>` di una classe, o il soggetto stesso), campioni per tipo, combinazioni, rivalutazione, esempi, messaggi su stderr, riepilogo e codice d'uscita in `main`
- [x] 4.3 `verify`: `TEST` salta a `Lfine`, `TEST_SEP` non si raggiunge; caso in `test/verifica/`
- [x] 4.4 `runtest` passa `--laws` ai test completi; fixture `test/leggi.cpl` + `.out` (leggi di funzioni astratte e concrete, classi con `<a>`, forma con corpo, esempi, test che passano) e `test/leggi_falliti.cpl` compile-only con i fallimenti e il riepilogo nel commento, verificati a mano; `./runtest`, `./verify_test.sh`, `./repl_test.sh` passano

## 5. Documentazione

- [x] 5.1 Manuale `docs/leggi in cpl2.md` (esempi eseguiti, "Cosa non c'e' ancora"), rimandi da `docs/contratti in cpl2.md` e `docs/classi in cpl2.md`, riga di `-l` dove il manuale elenca le opzioni
- [x] 5.2 `AGENTS.md` (leggi, test, `IMPLEMENTS_FUNC`, conteggio dei pcode implementati, opzione), note di `purefunctions.cpl` 13, `todo.md`

## 6. Prestazioni

- [x] 6.1 Callgrind prima e dopo su `fib(22)` e sul ciclo di metodi: nessun cambio per chiamata

## 7. Fuori programma

- [x] 7.1 `testaCorpo`: un `post` in coda alla fine di un pezzo incompleto di `--repl` era l'errore "'post' must be at the start or at the end ..." invece di "incompleto" (codice 2); ora alla fine del file la coda non si segnala (basta l'errore sul blocco aperto)
- [x] 7.2 Un'astratta e' un tipo nominale (purefunctions.cpl 13.3, segnalato su pf.cpl): `tipoAstratta` in `procObj::tipoA`, requisito in `function-conformance`, casi in `test/leggi.cpl`, manuale sezione 4.1; callgrind invariato
