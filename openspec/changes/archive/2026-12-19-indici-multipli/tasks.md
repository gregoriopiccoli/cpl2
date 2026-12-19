# Tasks

## 1. Grammatica e compilatore

- [x] 1.1 `cpl2.gram`: `indice`/`indice_list`, `ref ::= ref LSQ indice COMMA indice_list RSQ` -> `MULTISLICE n`, `aexpr ::= ref LSQ indice COMMA indice_list RSQ ASSIGN expr` -> `MULTISTORESLICE n`; togliere le due regole `GENERIC_INST` con la virgola nelle espressioni; lemon senza conflitti; `cpl2.c`/`cpl2.h` rigenerati
- [x] 1.2 `pcodes.h`/`pcodes.c`: `P_MULTISLICE 160`, `P_MULTISTORESLICE 161`, `MAX_PCODE 161`

## 2. Interprete

- [x] 2.1 `pcodeMultiSlice` (template -> come `GENERIC_INST n`, altrimenti `multislice`) e `pcodeMultiStoreSlice`, in `makePCode()`; operandi sullo stack durante la chiamata
- [x] 2.2 `obj::multislice`/`multistoreslice` di default: la catena di `slice`/`storeslice`
- [x] 2.3 `instanceObj::multislice`/`multistoreslice`; `classObj::posMultislice`/`posMultistoreslice` in `checkMetodiSpeciali()` con i messaggi di forma
- [x] 2.4 Callgrind: `fib(22)`, il ciclo di metodi, un ciclo di `a[i]` prima e dopo

## 3. verify

- [x] 3.1 `P_MULTISLICE` come `GENERIC_INST` su un generico del modulo, altrimenti come `SLICE`; `P_MULTISTORESLICE` come `STORESLICE`
- [x] 3.2 `test/verifica/indici_multipli.cpl` + `.ver`; i `.ver` dei generici invariati; `verify_test.sh`

## 4. Fixture

- [x] 4.1 `test/indici_multipli.cpl` + `.out`: catena su array/dict/tuple misti, assegnazione, `const`, promozione, classi con `Multislice`/`Multistoreslice` (anche variadici ed ereditati), generici istanziati con la nuova forma; errori a runtime nei `try`
- [x] 4.2 `test/indici_multipli_err.cpl`: forma sbagliata dei metodi (in commento, verificata a mano)
- [x] 4.3 `runtest` (gli output delle fixture dei generici invariati, `pcd_vecchi` con `GENERIC_INST`), `verify_test.sh`, `repl_test.sh`

## 5. Documentazione

- [x] 5.1 `docs/tipi in cpl2.md` (contenitori), `docs/classi in cpl2.md` (metodi speciali, "Cosa non c'è ancora"), `docs/generici in cpl2.md` (istanziazione in un'espressione, la restrizione dopo la virgola); esempi eseguiti
- [x] 5.2 `AGENTS.md` (metodi speciali, togliere "Multiple indexes (`Multislice`) are not done", generici), `todo.md`
