# Tasks

## 1. Call
- [x] 1.1 `posCall`, chiamata posizionale e per nome, purezza (D1, D2)
- [x] 1.2 Istanze nei tipi firma (D3)

## 2. Done
- [x] 2.1 `posDone`, errore di compilazione nel `with`, lista delle istanze a fine costruzione, `Clone` e `Retrieve` (D4, D5)
- [x] 2.2 Coda nel GC e punto di esecuzione su `LINE` (D6, D7, D8)
- [x] 2.3 Una volta sola, `o.Done()`, `inherited()`, errori, invarianti (D9, D10, D12)
- [x] 2.4 Fine del programma, sessione, `-b` (D11)
- [x] 2.5 Callgrind; GC a ogni allocazione con sanitizer

## 3. verify e traduzione
- [x] 3.1 `Call` risolto, forma dei due metodi nella tabella delle classi (D15)
- [x] 3.2 Effetti dei `Done` a ogni `LINE`, cicli, `try`, chiamate (D16-D18); prova con programmi casuali che nessun `proved` sia falso
- [x] 3.3 `native auto`: `i()` e istanze con `Done` create e perse nel C++

## 4. Test e documenti
- [x] 4.1 `test/done.cpl`, `test/call.cpl` e casi `_err`; `test/verifica/`; `repl_test.sh`, `native_test.sh`
- [x] 4.2 Manuali `classi`, `tipi`, `contratti`, `verify`, `librerie native`, `cpl2 per LLM`; `AGENTS.md`
- [x] 4.3 Tutte le suite
