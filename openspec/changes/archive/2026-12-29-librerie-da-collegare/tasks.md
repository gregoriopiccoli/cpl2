# Tasks

## 1. Compilatore
- [x] 1.1 Regola in `cpl2.gram`, `link` contestuale, stati dello scanner per un `native` a inizio istruzione (D1); rigenerare e controllare che lemon non dia conflitti
- [x] 1.2 Controllo dei nomi, elenco nel `parserState` azzerato a ogni sorgente (D4, D5)
- [x] 1.3 `costruisci.c`: `-l` in fondo al comando (D3, D5)

## 2. Test
- [x] 2.1 `native_test.sh`: un nome, piu' nomi, ripetizioni, libreria assente, nomi rifiutati, due sorgenti nello stesso comando, uso senza `--build`
- [x] 2.2 Il `.pcd` con e senza la riga e' lo stesso, a parte i `LINE`; `.pcd` delle fixture identici; tutte le suite

## 3. Documenti
- [x] 3.1 `docs/web/sqlite.cpl` con `native link "sqlite3"`, `crea.sh`, `LEGGIMI.md`; provare con `prova_sqlite.cpl`
- [x] 3.2 `docs/librerie native in cpl2.md` 8 e 10, `docs/cpl2 per LLM.md`, `AGENTS.md`

## 4. Windows
- [ ] 4.1 Provare `native link "z"` e `"sqlite3"` con MinGW-w64, statica e con la sola `.dll` (D8)
