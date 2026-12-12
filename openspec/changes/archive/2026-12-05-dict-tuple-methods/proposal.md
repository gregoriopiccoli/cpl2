# Proposal

## Why

Dizionari e tuple si leggono e si scrivono solo per chiave o per indice: non si può sapere quante
voci ha un dict, se contiene una chiave, toglierne una o elencarne le chiavi, e una lettura di
chiave assente è sempre un errore. Il registro dei metodi built-in, già usato da `str` e
`array`, permette di aggiungere queste operazioni come metodi senza nuova sintassi.

## What Changes

- **Metodi di `dict`**: `Len()`, `Has(key)`, `Get(key, fallback)`, `Remove(key)`, `Keys()`,
  `Values()`, `Clear()`. Le chiavi passano per `print()` come in `d[k]`; `Keys()` restituisce le
  chiavi **ordinate** (confronto byte per byte delle stringhe) e `Values()` i valori nello stesso
  ordine; `Remove` di una chiave assente è un errore, `Get` dà `fallback` (o `nil`).
- **Metodi di `tuple`**: `Len()` e `ToArray()` (copia degli elementi in un array nuovo).
- **Riceventi letterali**: `{"a":1}.Len()` e `|1,2|.Len()` (due regole `ref`, nessun conflitto
  lemon).
- **Macro dei built-in**: il genere di parametro `P_NOTANY` (qualunque valore tranne `nil`) e i
  tipi di ritorno `array[any]` e `array[str]` (in cpl2 non c'è un tipo `array` senza elementi).
- Il parametro di `Get` si chiama `fallback` e non `default`: `default` è una parola riservata
  del C++ e le macro usano il nome del parametro come variabile del corpo.

## Capabilities

### New Capabilities

- `dict-methods`: i metodi del tipo `dict`, l'ordine di `Keys`/`Values`, gli errori, il letterale
  dict come ricevente.
- `tuple-methods`: i metodi del tipo `tuple` e il letterale tupla come ricevente.

### Modified Capabilities

(nessuna)

## Impact

- `interpreter.cpp`: `NATIVE_METHODS(dict)` e `NATIVE_METHODS(tuple)`, `load`/`store` in
  `dictObj` e `tupleObj`, `P_NOTANY`, i tipi di ritorno `array[any]`/`array[str]`.
- `cpl2.gram` e il generato `cpl2.c`: le regole dei due letterali.
- `test/`: fixture `dict_methods`, `tuple_methods`, `dict_methods_err`.
- `AGENTS.md`.
