## 1. Linguaggio
- [x] 1.1 `max` contestuale, grammatica, `START <n> M` (D6, D7)
- [x] 1.2 Interprete: contatore, chiamata sul posto, cessione, errori, divieti (D1-D4); rilettura dei punti che usano `theSecondario`
- [x] 1.3 `native auto` (D9) e impronta delle domande `=?`
- [x] 1.4 `verify` (D10)
## 2. Prove
- [x] 2.1 Fixture: una per scenario; errori di compilazione in `thread_test.sh`
- [x] 2.2 Programmi casuali: `max` 0, 1, 3, 8 e chiamate normali, la stessa uscita; anche tradotti
- [x] 2.3 ThreadSanitizer, sosta a ogni riga, sanitizer di memoria; tutte le suite
- [x] 2.4 Tempi di `fibt` con `max` 0, 1, 2, 4, 8, con e senza soglia, interpretato e tradotto; callgrind senza thread (D8)
## 3. Documenti
- [x] 3.1 `docs/thread in cpl2.md`, `docs/cpl2 per LLM.md`, `docs/verify in cpl2.md`, `AGENTS.md`
- [ ] 3.2 Prova su Windows
