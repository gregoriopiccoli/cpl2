# Tasks

## 1. Compilatore

- [x] 1.1 `module local` e `module local native auto` nella grammatica, zero conflitti; errori di posizione e di sessione
- [x] 1.2 `MODULE_LOCAL` come prima istruzione; gli altri sorgenti danno lo stesso `.pcd` di prima, byte per byte

## 2. Interprete

- [x] 2.1 `loadPcd` riconosce `MODULE_LOCAL`; pcode senza effetto
- [x] 2.2 Controllo in `IMPORT` e `FROM`, prima di eseguire e anche dalla cache; `Retrieve` escluso
- [x] 2.3 Simbolo `local`
- [x] 2.4 `callgrind` di `fib` e del ciclo di metodi: solo avvio

## 3. verify

- [x] 3.1 `import` refuted con il messaggio; simboli interni fra i nomi `local`

## 4. Test

- [x] 4.1 `moduli_test.sh`: ogni riga della tabella di D2, `import` e `from`, modulo gia' in cache, modulo rifiutato non eseguito
- [x] 4.2 Uscite dalla facciata: `geo.base`, `from geo import base`, `Dict`; `from` e `type` per esporre; istanza restituita
- [x] 4.3 Programma dentro la cartella, modulo interno come programma, sessione interattiva, `Retrieve`, `--jit`
- [x] 4.4 `module local native auto` con e senza libreria
- [x] 4.5 Errori di compilazione; `verify` sugli stessi casi
- [x] 4.6 Tutte le suite

## 5. Documentazione

- [x] 5.1 `docs/moduli in cpl2.md`: una sezione con facciata e modulo interno; `docs/cpl2 per LLM.md`
- [x] 5.2 `AGENTS.md`
