# Proposal

## Why

Gli array hanno solo la lettura e la scrittura per indice e il `for each`: non si possono
allungare, accorciare né sapere quanti elementi hanno. Il registro dei metodi built-in
(`builtin-methods`, fatto per `str`) permette di aggiungere queste operazioni come metodi
(`a.Append(x)`, `a.Len()`) senza nuova sintassi. Le firme dei metodi con parametri `any` fanno
emergere un difetto di stampa già presente: il tipo `any` si stampa `nil` (`<proc m.p(nil x)>`,
`array[nil]`), e `dict[T]` si stampa `array[T]`.

## What Changes

- **Metodi di `array`**: `Len()` (numero di elementi), `Append(any value)` (aggiunge in fondo),
  `Insert(not int index, any value)` (inserisce prima di `index`, `0`..`Len()`),
  `Remove(not int index)` (toglie e restituisce l'elemento). `Append` e `Insert` sono proc
  (risultato `nil`); `Remove` è una func. Un indice fuori dai limiti è un errore a runtime. Gli
  elementi non si controllano rispetto al tipo dichiarato dell'array, come per `a[i] := x`.
- **Ricevente letterale**: `[1,2,3].Len()` (una regola `ref ::= array_const DOT ID`, come per il
  letterale stringa; nessun conflitto lemon).
- **Parametri `any` nei built-in**: un nuovo genere di parametro (`P_ANY`) e il tipo di ritorno
  `any` per le macro dei built-in.
- **Stampa dei tipi**: il tipo `any` si stampa `any` dentro le firme e i tipi composti
  (`<proc m.p(any x) -- pcode>`, `array[any]`, `any|int`, `not any`); `dict[T]` si stampa
  `dict[T]`.

## Capabilities

### New Capabilities

- `array-methods`: i metodi del tipo `array` (`Len`, `Append`, `Insert`, `Remove`), i loro
  limiti ed errori, e il letterale array come ricevente.

### Modified Capabilities

- `type-checking`: aggiunge il requisito sulla stampa dei tipi (`any` e `dict[T]`).

## Impact

- `interpreter.cpp`: `NATIVE_METHODS(array)`, `arrayObj::load`/`store`, `P_ANY` e `BI_RIT_any`,
  una funzione di stampa dei tipi usata da firme e tipi composti, `dictType::print`.
- `cpl2.gram` e il generato `cpl2.c`: la regola del letterale array.
- `test/`: nuove fixture `array_methods` e `array_methods_err`, una fixture per la stampa dei tipi.
- `AGENTS.md`.
- Fuori ambito: la lettura e la scrittura per indice fuori dai limiti (`a[5]` su un array di due
  elementi termina oggi con un segmentation fault) resta un difetto da correggere a parte.
