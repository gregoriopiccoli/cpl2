# Tasks

## 1. Interprete

- [x] 1.1 Prefisso in `sys`, salvato e ripristinato con `currentDir` (caricamento, eccezioni, avvio, sessione interattiva)
- [x] 1.2 `loadModule`: nativi per nome scritto in una mappa separata, poi cache e file per nome completo; `unloadModules` li libera tutti
- [x] 1.3 `Retrieve`: ricerca dalla cartella del programma, ripiego sui moduli caricati per i nomi corti, errore se ambiguo
- [x] 1.4 `callgrind` di `fib` e del ciclo di metodi: solo avvio

## 2. verify

- [x] 2.1 `nomeQ` = nome completo; via i `#`; import incrociato con il programma principale
- [x] 2.2 Ogni `.ver` invariato

## 3. Test (`moduli_test.sh`, `test/moduli/`)

- [x] 3.1 Due `util` in due cartelle; lo stesso file con due nomi: una esecuzione, variabili e classi condivise (`is`)
- [x] 3.2 Nome completo in errori, `? modulo`, `? istanza`, `e.Module()`; `import failed` con il nome scritto
- [x] 3.3 Import incrociati e auto-import in una sottocartella; programma lanciato con `./`, da un'altra cartella, con percorso assoluto
- [x] 3.4 Nativi: `time.cpl` principale, `geo/math.cpl`, `import math` da una sottocartella
- [x] 3.5 `Save`/`Retrieve`: da una sottocartella, da un altro programma, file con il nome corto, nome ambiguo
- [x] 3.6 `--jit`, `--bench`, `--interactive`, `--laws` con un modulo che si chiama come il programma in una sottocartella
- [x] 3.7 Una libreria nativa accanto a un modulo in sottocartella
- [x] 3.8 `verify` sugli stessi programmi
- [x] 3.9 Tutte le suite

## 4. Documentazione

- [x] 4.1 `docs/moduli in cpl2.md` (nome completo, 7.1, sessione, `Save`/`Retrieve`), `docs/cpl2 per LLM.md`
- [x] 4.2 `AGENTS.md`: come funziona, `moduli_test.sh`, l'eccezione sulla compatibilita'
