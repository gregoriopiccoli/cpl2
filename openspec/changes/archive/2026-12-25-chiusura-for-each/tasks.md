## 1. Compilatore
- [x] 1.1 Grammatica: clausole della testa, comuni a istruzione e comprensioni; clausola ripetuta
- [x] 1.2 `while` prima di `with`, `until` staccato e rimesso dopo il corpo
- [x] 1.3 Invarianti all'uscita di `until`, con label nuove
- [x] 1.4 Stesso p-code di prima per tutte le fixture
## 2. verify
- [x] 2.1 Obbligo `invariant` quando il filtro `with` torna alla testa
- [x] 2.2 Fixture con i casi confutati eseguiti dall'interprete (a mano: gli esiti sono `not proved`, `controesempi.cpl` raccoglie solo i `refuted`)
## 3. Prove
- [x] 3.1 Fixture di `for each` e comprensioni: array, dict, tuple, enum, cicli annidati, `try`, errori a runtime con la riga
- [x] 3.2 Le stesse in `native auto`, contro l'interprete
- [x] 3.3 `elaborate`, sessione interattiva, continuazione con `\`
- [x] 3.4 Tutte le suite
## 4. Documentazione
- [x] 4.1 Manuali (contratti 4.1, verify 5.3, cpl2 per LLM), `AGENTS.md`, `parllelism.cpl` 11.1
