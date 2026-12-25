## Why
Il modulo `math` di cpl2 non ha tutti i nomi di quello del vecchio cpl: un sorgente che li usa non si puo' portare cosi' com'e'.

## What Changes
- Due funzioni nuove, `Power` e `Root`, sempre `float`.
- I nomi del vecchio cpl accanto a quelli di cpl2: `ArcSin`, `ArcCos`, `ArcTan`, `PI`.
- Valgono anche in `verify` e in `native auto`.
- Restano diverse, e il manuale lo dice: `Log(x)` (base 10 in cpl2, naturale nel vecchio cpl), `Sqr` di un int, i parametri obbligatori.

## Impact
- Spec: `math-module`. Nessun pcode nuovo, i `.pcd` di prima girano come prima.
- Codice: `cpl2_math.h`, `interpreter.cpp`, `traduci.c`, `verify.cpp`, `nativi/math.cpl`.
