# Tasks

## 1. Interprete

- [x] 1.1 `contextObj::controllaFine()` (vuoto), ridefinito in `funcVars`/`methFuncVars`: `result` nil e tipo non any -> il controllo di `store_result` con nil
- [x] 1.2 `ENDFUNC`: nel salto `p_endfunc` di `run()` e in `pcodeEndFunc::exec`, `if (tipocheckOpzione)` -> `controllaFine()`
- [x] 1.3 Callgrind: `fib(22)` e il ciclo di metodi senza `-c` (e con `-c`), prima e dopo; se serve la variante con il flag del frame (design D1)

## 2. verify

- [x] 2.1 Obbligo `type of result` a `ENDFUNC` per le func con risultato `T!` modellato
- [x] 2.2 Risultato non nil delle chiamate risolte e delle chiamate di valori di tipo astratto con risultato `T!`
- [x] 2.3 `test/verifica/risultato_assegnato.cpl` + `.ver` (un ramo che non assegna: refuted; assegnato sempre; `pf.cpl`: proved); il refuted in `controesempi.cpl`
- [x] 2.4 Rigenerare e controllare uno per uno i `.ver` che cambiano (`astratte_tipo.ver` e gli altri)

## 3. Fixture

- [x] 3.1 `test/type_check.cpl`: i casi della spec (un ramo, nil ammesso, metodo, func generica, uscita per eccezione) con gli errori nei `try`
- [x] 3.2 `runtest` (con `-c`: nessun fixture deve restituire nil da una func `T!`; se succede, correggere il fixture o segnalarlo), `verify_test.sh`, `repl_test.sh`

## 4. Documentazione

- [x] 4.1 `docs/tipi in cpl2.md` (quando i tipi sono controllati, `result`), `docs/verify in cpl2.md` (obblighi, chiamate), `docs/leggi in cpl2.md` 4.1; esempi eseguiti
- [x] 4.2 `AGENTS.md`, `todo.md`
