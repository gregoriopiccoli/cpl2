# Proposta: Len come accessore di str, array, dict e tuple

## Why

`Len` legge lo stato di un valore, non fa un'operazione: `a.Len` si legge come `a.Len()` ma senza
il rumore delle parentesi (`for i := 0 to a.Len-1`). Con la change accessori le classi hanno gia'
la regola "`o.X` vale `get_X()`": applicarla ai built-in da' una regola sola per tutto il
linguaggio, e una classe collezione con `get_Len` si usa come un array.

## What Changes

- **BREAKING** `s.Len`, `a.Len`, `d.Len`, `t.Len` (str, array, dict, tuple) valgono il numero di
  caratteri / elementi / voci / posizioni. `x.Len()` non funziona piu' (si chiamerebbe un int:
  `call (with interpreter) not implemented`) e `x.Len` non da' piu' il metodo legato.
- I built-in seguono la regola delle classi: un metodo built-in `get_X` di un tipo rende `v.X`
  un accessore in sola lettura; il metodo resta chiamabile come `v.get_X()` e si stampa
  `<func int str.get_Len() -- built-in>`. `v.X := ...` fallisce con `<tipo>: X e' in sola lettura`.
- Il metodo `Len` dei quattro tipi diventa `get_Len`; i messaggi d'errore del suo corpo restano
  `Len: ...` (il nome che l'utente scrive).
- Fixture e spec che usano `.Len()` passano a `.Len`.
- Fuori: le altre proprieta' (`Year`, `Hour`, `Message`, ...), in una change successiva; il nome
  nudo nei metodi.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `builtin-methods`: nuovo requisito sugli accessori `get_X` dei built-in; l'assegnazione a un
  accessore e' "in sola lettura".
- `string-methods`, `array-methods`, `dict-methods`, `tuple-methods`: `Len` e' un accessore
  (`s.Len`), firma `get_Len`.
- `typed-containers`, `variadic-parameters`: scenari che usano `.Len()`.

## Impact

- `interpreter.cpp`: `tabellaMetodi` (mappa accessori costruita in `cercaMetodo`), il `load` di
  `strObj`/`arrayObj`/`dictObj`/`tupleObj` (ramo accessore dopo i metodi) e lo `store` (sola
  lettura), le quattro `BUILTIN_FUNC(int, Len, ())` rinominate.
- Fixture con `.Len()`: `array_methods`, `contratti`, `dict_methods`, `index_bounds`,
  `variadici`, `referenza`, `referenza_err`, `str_methods`, `str_methods_err`,
  `tuple_methods`, `typed_ctor`; gli `.out` dei casi `x.Len := 1`.
- `AGENTS.md` (metodi di str/array/dict/tuple, costruttore tipizzato), `todo.md`.
- Nessun p-code nuovo; `a.Len` non alloca piu' il metodo legato.
