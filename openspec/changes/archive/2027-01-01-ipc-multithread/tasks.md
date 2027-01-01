## 1. Interprete
- [x] 1.1 `rete::nodo::sveglia()`, pipe su Unix e socket su Windows (D4)
- [x] 1.2 I due parametri di `Register`, l'oggetto `const` e gli errori (D1, D2)
- [x] 1.3 Un thread che esegue una richiesta e mette in coda la risposta, con riuso dei thread (D3, D6, D10)
- [x] 1.4 Coda e posti per server (D5); `Serve`, `Serve(0)`, `Serve(n)` (D7, D8)
- [x] 1.5 `Unregister` da un thread, `ipc.Server` di tutti (D9); fine del programma (D11); annidate (D12)
## 2. verify
- [x] 2.1 Firma e `pre of ipc.Register` (D13)
## 3. Prove
- [x] 3.1 `test/ipc_mod.cpl`: errori di `Register`, un programma che chiama se stesso con `threads`
- [x] 3.2 `ipc_test.sh`: piu' clienti insieme con `multithread` e con `threads` 1, 2, 8 (quante insieme, mai piu' di `n`), errori del metodo, `timeout`, `Unregister` da un metodo, server ucciso e server finito con chiamate in corso
- [x] 3.3 `ipc_thread_casuali.py`, server `threads` e piu' clienti: le risposte sono quelle del modello, il totale `shared` torna
- [x] 3.4 ThreadSanitizer, sosta a ogni riga, sanitizer di memoria; tutte le suite
- [x] 3.5 Tempi: una chiamata vuota con e senza `threads`; otto clienti con un metodo da 10 ms; callgrind senza `ipc`
## 4. Documenti
- [x] 4.1 `nativi/ipc.cpl`, `docs/ipc in cpl2.md`, `docs/thread in cpl2.md`, `docs/verify in cpl2.md`, `docs/cpl2 per LLM.md`, `AGENTS.md`
- [ ] 4.2 Prova su Windows
