## Why
In cpl2 non c'e' modo di trasformare un testo in un numero: un numero letto da un file, da un socket o dalla tastiera resta testo, e ogni programma si deve scrivere la conversione. Dal modulo `builtin` del vecchio cpl mancano anche `Max` e `Min` su quanti valori si vuole e di ogni tipo confrontabile, e `mod` con i `float`.

## What Changes
- Tre built-in: `IntVal(text, fallback)`, `FloatVal(text, fallback)`, `Val(text, fallback)`. Un testo che non e' un numero da' `fallback`, cioe' `nil` se non si passa.
- Due built-in: `Max(values ...)` e `Min(values ...)`, su numeri, stringhe, date e orari; i `nil` si saltano.
- `mod` con almeno un operando `float` da' il resto come `float`; oggi e' un errore.
- I built-in possono avere un parametro variadico (serve a `Max` e `Min`).

## Impact
- Spec: `builtin-functions`, `interpreter-pcodes`, `contract-verifier`, `native-translation`.
- Nessun pcode nuovo e nessuna versione nuova. Un `.pcd` di prima che faceva `7.5 mod 2` si fermava con un errore, ora da' `1.5`.
- Un programma che dichiara gia' una sua `Val` o `Max` usa la sua, come per ogni built-in.
- Codice: `interpreter.cpp`, `basetypes.cpp`, `cpl2_testo.h`, `cpl2_auto.h`, `traduci.c`, `verify.cpp`, `nativi/builtin.cpl`, manuali.
