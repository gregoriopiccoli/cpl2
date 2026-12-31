## 1. Linguaggio
- [x] 1.1 La testa eseguita da chi lancia e la chiamata rifatta con i valori salvati (D5): una prova per func, metodo, metodo inoltrato, `post` ereditati, invarianti, `old`, variadici, nomi
- [x] 1.2 `pool` contestuale, grammatica, `START <n> C` (D9, D12)
- [x] 1.3 La coda e i posti: partenza, fine, attesa, risveglio (D1-D3), cessione a nessuno (D6), `own` (D7), generatori (D8)
- [x] 1.4 `Result` e `Join` su un lavoro in coda (D4), fine del programma e stallo (D11)
- [x] 1.5 Riuso dei thread del sistema, con la misura prima e dopo (D10)
- [x] 1.6 `native auto` e impronta delle domande `=?`
- [x] 1.7 `verify` (D13)
## 2. Prove
- [x] 2.1 Fixture: una per scenario; sintassi, sessione, `-b`, fine del programma in `thread_test.sh`
- [x] 2.2 `thread_casuali.py` con `pool` 1, 2, 8, da solo e mescolato a `start` e `start max`; anche tradotti
- [x] 2.3 ThreadSanitizer, sosta a ogni riga, sanitizer di memoria, caccia ai blocchi; tutte le suite
- [x] 2.4 Tempi: mille lavori medi con `pool` 1, 2, 4, 8 contro un canale con altrettanti thread; una ricorsione con soglia contro `start max`; callgrind senza thread
## 3. Documenti
- [x] 3.1 `docs/thread in cpl2.md` (quando `start`, `max`, `pool` o un canale), `docs/cpl2 per LLM.md`, `docs/verify in cpl2.md`, `AGENTS.md`
- [ ] 3.2 Prova su Windows
