## 1. Linguaggio
- [x] 1.1 `start`, `own ... when`, `shared`, tipo `thread[T]`: grammatica, messaggi, pcode
- [x] 1.2 Errori di compilazione: `shared` fuori da `own`, `own` annidati, `yield` in `own`, `when` con altre variabili
## 2. Interprete
- [x] 2.1 Il turno e lo stato per thread, provato con un solo thread e poi a ogni riga
- [x] 2.2 `start`, `Join`, `Result`, `Finished`, `Join(tt)`, `JoinAny(tt)`, errori, fine del programma
- [x] 2.3 Cessione: gusci, risorse con proprietario, messaggi con la riga
- [x] 2.4 `own`, `when`, `all threads are waiting`
- [x] 2.5 Attese che lasciano il turno: pipe, `Exec` e `Wait`, socket, `Sleep`; `os.Error()` per thread; lucchetto dei gruppi
- [x] 2.6 Sessione interattiva, `-b`, `Save` e `Clone` di un thread
## 3. Strumenti
- [x] 3.1 `verify`: `start of f`, `own`, `when`, valori ceduti
- [x] 3.2 `native auto`, `elaborate`, impronte delle domande
## 4. Prove
- [x] 4.1 Fixture ed errori; tre pipe, venti programmi quattro alla volta, scrivere e leggere lo stesso programma
- [x] 4.2 Programmi casuali contro un modello; tutte le suite cambiando turno a ogni riga e con i sanitizer
- [x] 4.3 Callgrind prima e dopo; costo di D7 su array di istanze
## 5. Documenti
- [x] 5.1 Manuale `docs/thread in cpl2.md`, `docs/cpl2 per LLM.md`, `docs/verify in cpl2.md`, `docs/os in cpl2.md`, `AGENTS.md`
- [ ] 5.2 Prova su Windows
