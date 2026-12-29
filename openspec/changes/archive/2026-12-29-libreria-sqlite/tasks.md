# Tasks

## 1. Libreria
- [x] 1.1 `lib/sqlite.cpp` con `sqlite3.h`: apertura con le opzioni, frasi, valori, chiusura (D8, D9, D10)
- [x] 1.2 `lib/sqlite.cpl`: `DB`, `Connection`, `ResultSet[T]` (D2-D9, D13)
- [x] 1.3 `Makefile` e `.gitignore`, anche senza il pacchetto di sviluppo (D11)

## 2. Prove
- [x] 2.1 `sqlite_test.sh`: colonne e attributi, tipi, NULL, errori, zero righe, chiusure, scritture durante la lettura, due connessioni, sola lettura; saltata con una nota se manca la libreria
- [x] 2.2 Righe casuali contro Python (`sqlite3`); GC a ogni allocazione; memoria e tempo con un milione di righe
- [x] 2.3 Esiti di `cpl2-verify lib/sqlite` letti uno per uno e conservati, come per `tui`; tutte le suite

## 3. Esempi e documenti
- [x] 3.1 Esempi sulla libreria, `docs/web/sqlite.*` e `crea.sh` tolti, dopo averne confrontato le uscite
- [x] 3.2 `docs/sqlite in cpl2.md`, `docs/librerie native in cpl2.md`, `docs/cpl2 per LLM.md`, `AGENTS.md`

## 4. Windows
- [ ] 4.1 Compilare e provare con MinGW-w64
