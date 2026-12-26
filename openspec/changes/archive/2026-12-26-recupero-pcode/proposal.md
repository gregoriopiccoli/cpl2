# Recuperare i codici di DIV e OLD

## Why
`DIV` (4) restava solo per la compatibilita' con i `.pcd` di prima della change divisione-float, e `OLD` (75) non e' mai emesso. cpl2 non e' ancora distribuito: non serve spendere codici per una compatibilita' che nessuno usa.

## What Changes
- `DIV` e `OLD` non esistono piu': 4 e 75 sono liberi per i prossimi pcode.
- Un `.pcd` con un codice libero non si carica: `x.pcd: unknown pcode 4: recompile the source`.
- La fixture `pcd_vecchi/divisione_0_0_3` si toglie.
- Da ora la compatibilita' con i `.pcd` di prima si decide change per change, chiedendolo al proprietario del progetto.

## Impact
`pcodes.h`, `pcodes.c`, `pcodeinterp.h`, `interpreter.cpp`, `verify.cpp`. Il compilatore non cambia, la versione del p-code nemmeno.
