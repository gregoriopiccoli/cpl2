## 1. Interprete
- [x] 1.1 Il tipo `channel[T]`, il costruttore, tipi e inferenza, `Iterable`
- [x] 1.2 `Send`, `Next`, `Eof`, `Close`, `Len`, `for each`; attese, elemento tenuto da `Eof`
- [x] 1.3 Cessione all'ingresso, proprietario all'uscita; `Clone`, `const`, `Save`, stampa
## 2. Strumenti
- [x] 2.1 `verify`: tipi, effetti, obblighi
- [x] 2.2 `nativi/builtin.cpl`; `native auto` provato con le fixture
## 3. Prove
- [x] 3.1 Fixture ed errori: piu' scrittori e lettori, chiusura da ogni lato, file spediti, stalli
- [x] 3.2 Programmi casuali contro un modello, anche tradotti; un turno a ogni riga e sanitizer
- [x] 3.3 Callgrind senza canali; tempi contro `shared` e `own ... when`
## 4. Documenti
- [x] 4.1 `docs/thread in cpl2.md`, `docs/cpl2 per LLM.md`, `docs/verify in cpl2.md`, `AGENTS.md`
- [ ] 4.2 Prova su Windows
