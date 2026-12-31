## 1. Base
- [x] 1.1 Momento esclusivo, thread liberi, `thread_local` (D1, D2)
- [x] 1.2 GC con una lista per thread; scelta della soglia misurando tempo e memoria (D3)
- [x] 1.3 Tabelle al primo uso, nomi, cache delle istruzioni (D6)
- [x] 1.4 Build con ThreadSanitizer e con una raccolta ogni 50 oggetti
## 2. Attese e scambi
- [x] 2.1 `own` e `when` con lucchetti propri (D4)
- [x] 2.2 Canali e generatori lanciati (D5)
- [x] 2.3 Pipe e programmi lanciati (D9); file, socket, zip, `os.Cd`
## 3. Il resto
- [x] 3.1 Oggetti `const` letti insieme (D7); stampe intere (D8)
- [x] 3.2 Corpi C++: senza oggetti, con oggetti e versione 6, scritti a mano (D10)
- [x] 3.3 `Done`, `Timer`, eventi, `Retrieve`, `-i`, `-b`, fine del programma (D11)
## 4. Prove
- [x] 4.1 Fixture nuove: una per scenario; quelle che stampano da piu' thread non dipendono piu' dall'ordine
- [x] 4.2 Tutte le suite; programmi casuali di thread, canali e generatori, anche tradotti; ripetuti sotto carico in cerca di blocchi
- [x] 4.3 ThreadSanitizer su fixture e programmi casuali: zero segnalazioni; sanitizer di memoria
- [x] 4.4 `thread_parassiti.sh`: ogni fixture con due thread che lavorano accanto
- [x] 4.5 Tempi con 1, 2, 4, 8 thread e callgrind senza thread, confrontati con le tabelle del progetto
- [x] 4.6 Le librerie del progetto ricompilate; `native_test.sh` prova il rifiuto delle versioni da 2 a 5
## 5. Documenti
- [x] 5.1 `docs/thread in cpl2.md`: insieme, ordine delle stampe, quando conviene `own`; `docs/cpl2 per LLM.md`, `docs/librerie native in cpl2.md`, `AGENTS.md`, `parllelism.cpl`; lo scopo della spec `threads`
- [ ] 5.2 Prova su Windows (si compila con mingw, mai eseguito)
