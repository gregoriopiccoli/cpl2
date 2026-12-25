# Tasks

## 1. Interprete
- [x] 1.1 `fileObj`: guardare la riga corrente senza consumarla, su disco e in memoria (D5)
- [x] 1.2 `Save` scrive `*--*`; `Retrieve` lo pretende (D1, D2)
- [x] 1.3 `SaveTerm`, `RetrieveTerm`, `Retrieve(fallback)` (D3, D4)
- [x] 1.4 `lettore`: il vecchio formato (D6)

## 2. Descrizioni
- [x] 2.1 Firme in `verify.cpp` e `nativi/file.cpl`, esempi compresi (D9)

## 3. Test
- [x] 3.1 `test/serializzazione.cpl`: fine valore, gruppi, `fallback`, conto delle righe, errori; su disco e in memoria
- [x] 3.2 File del vecchio cpl costruiti a mano: ogni riga della tabella di D6, istanze annidate, `O<n>`, CRLF, BOM, valori dei due formati nello stesso file
- [x] 3.3 Fixture ed esempi che contengono il testo di `Save` aggiornati; tutte le suite; GC a ogni allocazione; callgrind
- [ ] 3.4 Prova con un file vero del vecchio cpl (serve dal proprietario)

## 4. Documenti
- [x] 4.1 `docs/moduli in cpl2.md` 4.2 (formato, gruppi, vecchi file; correggere la frase su `O<n>`), `docs/cpl2 per LLM.md`, `serialization.cpl`, `AGENTS.md`
