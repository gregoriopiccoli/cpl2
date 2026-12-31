## Why
Il corpo di un generatore resta all'interprete, e `native auto` sulla sua firma e' un errore: l'ultima eccezione a "si traduce tutto". Un generatore che calcola molto fra due `yield` va piano anche in un modulo tradotto.

## What Changes
- Un generatore di un modulo o di una classe `native auto`, o con `native auto` nella firma, si traduce in C++. Uscita, errori e righe sono quelli del corpo cpl2.
- `a generator cannot be 'native'` resta per `native` e `native ...`, il cui C++ e' scritto a mano.

## Impact
- Requisiti cambiati in `native-translation` e `generators`, uno nuovo in `native-libraries`.
- Codice: `parser.c`, `misto.c`, `cpl2_oggetti.h`, `cpl2_native.h`, `interpreter.cpp`, `oggetti.cpp`.
- Interfaccia delle librerie: versione 5, solo aggiunte. La chiede solo una libreria con un generatore tradotto; quelle di prima vanno come prima. Nessun pcode nuovo.
