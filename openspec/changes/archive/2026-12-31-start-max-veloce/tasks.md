## 1. Interprete
- [x] 1.1 Il contatore isolato e la strada corta (D1, D2), con i `pre` (D3) e `--check`; la memoria dei `threadObj`
- [x] 1.2 `Result()` diretto (D4), non nei passi di un corpo misto
- [x] 1.3 Lavori di `max` ai thread del pool (D7), posto chiuso dopo un lavoro minuscolo (D8)
- [x] 1.4 Attesa breve in `Result` e `Join` (D9)
## 2. Traduzione
- [x] 2.1 `start max`, `Result`, `Join` in `traduci.c` (D5), anche con `pre`; il numero letterale o variabile
- [x] 2.2 Errori non chiesti, con valore, modulo e riga; `own` (D6)
- [x] 2.3 Versione 7: `cpl2_native.h`, `libreria.cpp`, avviso per quelle da 2 a 6 (D10); ricompilare le librerie degli esempi e di `lib/`
## 3. Prove
- [x] 3.1 Una fixture per scenario; `thread_max`, `native_max` e `thread_modi` con la stessa uscita di oggi
- [x] 3.2 `thread_casuali.py` con `max`, interpretato e tradotto; un generatore di ricorsioni con thread in variabili locali, errori, `pre` e `str`, tradotto e no con la stessa uscita
- [x] 3.3 ThreadSanitizer (anche il C++ generato), sosta a ogni riga, sanitizer di memoria, caccia ai blocchi; tutte le suite
- [x] 3.4 Tempi della tabella del design e dei cicli di lavori brevi; callgrind senza thread prima e dopo
## 4. Documenti
- [x] 4.1 `docs/thread in cpl2.md` (soglia, posto chiuso, tempi nuovi), `docs/librerie native in cpl2.md`, `docs/traduzione in C++ in cpl2.md`, `docs/cpl2 per LLM.md`, `AGENTS.md`
- [x] 4.2 Togliere `prototipo.diff`
- [ ] 4.3 Prova su Windows
