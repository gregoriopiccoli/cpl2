# Sort degli array, Compare e leggi generiche

## Why
Gli array non si possono ordinare: nel vecchio cpl c'e' `Sort`. Una funzione di confronto sbagliata da' un ordine sbagliato senza errori, quindi serve anche un modo per dire che una funzione *e'* un confronto e per provarlo. `sort.cpl` lo abbozza: un'astratta generica `compare` con le sue leggi, implementata da `<compare[int]>`. La dichiarazione funziona gia'; le leggi di una func generica no (`test rev: no laws`).

## What Changes
- `a.Sort()` ordina sul posto in modo crescente e restituisce l'array stesso; `a.Sort(f)` usa `f`, che torna -1, 0 o 1.
- `Compare`, astratta generica predefinita: `func [T] int! Compare(T a, T b) pure abstract`, con tre leggi. `Sort` accetta solo funzioni che dichiarano `<Compare[...]>`.
- Leggi generiche: `law [T] f.nome(T a, T b) ...` per una func generica `f`. `test g for each [...]` prova le leggi di `f` con i tipi di `<f[...]>`.
- `verify` controlla l'argomento di `Sort`.

## Impact
- `cpl2.gram`, `parser.c`, `interpreter.cpp`, `verify.cpp`, `nativi/builtin.cpl`, un sorgente cpl2 predefinito con il suo p-code.
- Compatibilita': nessun pcode nuovo e nessuna versione nuova; i `.pcd` di prima girano come prima, senza codice apposta.
