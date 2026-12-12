# Tasks

## 1. Macro e registro

- [x] 1.1 Aggiungere `P_NOTANY`/`bi_notany`, `BI_RIT_array_any`, `BI_RIT_array_str` (design D4), `BI_SELF_dict`/`BI_SELF_tuple` e gli override `load`/`store` di `dictObj` e `tupleObj` (D1), più la cancellazione di una chiave in `dictObj` (D2); verificare con `make` e `./runtest` (77 superati)

## 2. Metodi

- [x] 2.1 Scrivere `Len`, `Has`, `Get`, `Remove`, `Keys`, `Values`, `Clear` in `NATIVE_METHODS(dict)` (D2, D3, D5); verificare a mano ogni scenario di `dict-methods` su variabili, e un `Remove`/`Clear` dentro un `for each` sullo stesso dict (le chiavi tolte non vengono visitate, nessun crash)
- [x] 2.2 Scrivere `Len` e `ToArray` in `NATIVE_METHODS(tuple)`; verificare a mano ogni scenario di `tuple-methods` su variabili

## 3. Letterali

- [x] 3.1 In `cpl2.gram` aggiungere `ref ::= dict_const DOT ID` e `ref ::= tuple_const DOT ID` (D6) e rigenerare `cpl2.c`/`cpl2.h` con `lemon` (exit 0, nessun conflitto); verificare con `make`, `? {"a":1,"b":2}.Len()` e `? |1,2,3|.Len()`

## 4. Fixture e documentazione

- [x] 4.1 Creare `test/dict_methods.cpl` + `.out`, `test/tuple_methods.cpl` + `.out` (scenari che stampano, firme, letterali) e `test/dict_methods_err.cpl` compile-only con gli errori di dict e tuple in commento; verificare con `make && ./runtest` e lanciando a mano ogni riga d'errore con `./interpreter -c`
- [x] 4.2 In `AGENTS.md` documentare i metodi di dict e tuple, l'ordine di `Keys`, `fallback`, `P_NOTANY` e i ritorni array; verificare con `grep -n 'NATIVE_METHODS(dict)\|fallback' AGENTS.md`

## Workflow follow-up

- Archiviare la change creando le spec `dict-methods` e `tuple-methods`.
