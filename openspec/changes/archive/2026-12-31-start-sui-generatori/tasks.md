## 1. Interprete
- [x] 1.1 `start` di un generatore: testa, cessione, thread, `channel[T]`
- [x] 1.2 Fine, errore del corpo ai lettori, errore non ricevuto
- [x] 1.3 `Close()` da fuori, canale non piu' usato, fine del programma
## 2. Strumenti
- [x] 2.1 `verify`: obbligo, tipo ed effetti
- [x] 2.2 Corpi tradotti in C++ provati con le fixture e i programmi casuali
## 3. Prove
- [x] 3.1 Fixture ed errori: catene, metodi e generici, piu' lettori, errori, uscite anticipate, generatori infiniti
- [x] 3.2 Programmi casuali: con `start` e senza `start` la stessa uscita; un turno a ogni riga e sanitizer
- [x] 3.3 Callgrind senza thread; tempo di una catena
## 4. Documenti
- [x] 4.1 `docs/thread in cpl2.md`, `docs/generatori in cpl2.md`, `docs/cpl2 per LLM.md`, `docs/verify in cpl2.md`, `AGENTS.md`, `parllelism.cpl`
- [ ] 4.2 Prova su Windows
