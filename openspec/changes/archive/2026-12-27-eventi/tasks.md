## 1. Decisioni
- [x] 1.1 Rivedere con il proprietario D3, D8, D10, D11 e il rinvio della seconda forma (confermati il 2026-12-27)
## 2. Compilatore
- [x] 2.1 Grammatica di `event` (modifies, freccia, `until`) e di `observer x.e`, senza conflitti lemon
- [x] 2.2 P-code del corpo dell'evento, `OBSERVER`, errori di compilazione
## 3. Interprete
- [x] 3.1 Eventi: dichiarazione, emissione, `until`, chi puo' emettere
- [x] 3.2 Osservatori: controlli a `ENDCLASS`, collegamento per attributi, variabili di modulo e moduli
- [x] 3.3 Derivate, `<I>`, `Clone`, `Retrieve`, `Done`; prova con un GC a ogni allocazione
- [x] 3.4 `native auto`, `domande.c`; Callgrind su codice senza eventi
## 4. verify
- [x] 4.1 Obblighi dell'osservatore (D17) e di chi emette (D18)
- [x] 4.2 Fatti dopo l'emissione (D19, D20), effetti di chi emette
- [x] 4.3 Programmi casuali contro un modello in Python, `proved` compresi
## 5. Documenti
- [x] 5.1 Manuale `docs/eventi in cpl2.md`, `classi`, `verify`, `cpl2 per LLM`, `purefunctions.cpl` 9b, `AGENTS.md`
- [x] 5.2 Tutte le suite
