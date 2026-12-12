# Tasks

## 1. Stampa dei tipi

- [x] 1.1 Aggiungere `stampaTipo()` e usarla in ogni stampa di tipo componente e di firma (design D3), correggendo `dictType::print`; verificare con un sorgente di appoggio che stampi una proc con parametri `any`/`?`, una func con ritorno `any`, `array[any]`, `dict[int]`, `tuple[int,any]`, `any|int`, `not any`, un tipo func con `any`, e `? nil`; poi `make && ./runtest` (72 superati)

## 2. Metodi di array

- [x] 2.1 Aggiungere `P_ANY`/`bi_any` e `BI_RIT_any` alle macro dei built-in (D2) e `BI_SELF_array`, `arrayObj::load`/`store` (D1); verificare con `make`
- [x] 2.2 Scrivere `Len`, `Append`, `Insert`, `Remove` in `NATIVE_METHODS(array)` con il controllo dei limiti; verificare a mano ogni scenario di `array-methods` su variabili, compreso l'array condiviso, il parametro per nome, la stampa delle quattro firme e `--typecheck` con `Append("x")` su `array[int]`

## 3. Letterale array

- [x] 3.1 In `cpl2.gram` aggiungere `ref ::= array_const DOT ID` (D4) e rigenerare `cpl2.c`/`cpl2.h` con `lemon` (exit 0, nessun conflitto); verificare con `make`, `? [1,2,3].Len()` e `? [1,2].Remove(0)`

## 4. Fixture e documentazione

- [x] 4.1 Creare `test/array_methods.cpl` + `.out` (scenari che stampano, anche un array di stringhe e un `Append(nil)`), `test/array_methods_err.cpl` compile-only con gli errori in commento, e `test/type_print.cpl` + `.out` per la stampa dei tipi; verificare con `make && ./runtest` e lanciando a mano ogni riga d'errore con `./interpreter -c`
- [x] 4.2 In `AGENTS.md` documentare i metodi di `array`, `P_ANY`/`BI_RIT_any`, `stampaTipo()` (con il limite dell'alias nudo di `any`) e il letterale array come ricevente; verificare con `grep -n 'stampaTipo\|NATIVE_METHODS(array)' AGENTS.md`

## Workflow follow-up

- Archiviare la change creando la spec `array-methods` e aggiungendo il requisito in `openspec/specs/type-checking/spec.md`.
- Proporre a parte la correzione dell'accesso per indice fuori dai limiti (`a[5]`).
