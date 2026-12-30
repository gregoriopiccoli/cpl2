## Why
`import moduli.a.uno` carica `<module moduli.a.uno>` ma lo rende visibile come `uno`: il nome scritto e stampato non esiste, e due moduli con la stessa ultima parte non si possono importare insieme.

## What Changes
- `import geo.base` crea in chi importa un `geo` che contiene `base`; `import geo.altro` aggiunge `altro` allo stesso `geo`. Si usano `geo.base.x` e `geo.altro.x`.
- Se si importa anche il modulo `geo`, i suoi nomi e quelli della cartella stanno insieme; uno scontro e' un errore all'import.
- Il simbolo corto `base` non c'e' piu'. **BREAKING**: i sorgenti che lo usano si correggono, i `.pcd` con un import puntato si ricompilano (deciso dal proprietario, 2026-12-30).
- `observer geo.base.e` e `reads geo.base` accettano il nome con i punti.

## Impact
- Versione del p-code `0.0.5`, stessi pcode. I `.pcd` di prima senza import puntati girano come prima.
- Codice: `cpl2.gram`, `parser.c`, `interpreter.cpp`, `verify.cpp`, `traduci.c`, `misto.c`; manuali, prove.
- Fuori da qui: `import a.b as x`.
