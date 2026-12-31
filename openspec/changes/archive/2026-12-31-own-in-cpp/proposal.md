## Why
Una func che contiene `own` resta tutta all'interprete, anche se e' `native auto`: e' un'eccezione a "si traduce tutto" e lascia lenti anche i calcoli scritti attorno a `own`.

## What Changes
- Una func `native auto` con `own`, anche con `when`, si traduce in C++. Uscita, errori e righe sono quelli del corpo cpl2.
- La nota `uses 'own': it runs in the interpreter` non c'e' piu'.

## Impact
- Requisito nuovo in `native-translation`.
- Codice: `turni.cpp`, `oggetti.cpp`, `cpl2_oggetti.h`, `misto.c`, `parser.c`, `traduci.c`. L'interfaccia delle librerie resta la 4: i passi nuovi usano `step`. Nessun pcode nuovo; una func con `own` compilata prima non era nella libreria, quindi le librerie di prima vanno come prima.
