## Why
`start max` serve a dividere un calcolo senza un impianto di thread, ma ha senso solo se decidere di proseguire nel thread corrente non costa quasi niente. Oggi una chiamata sul posto costa circa 0,3 microsecondi piu' di una normale, in un corpo tradotto circa mezzo microsecondo contro uno o due nanosecondi, e senza una soglia `fib(25)` con `max 8` passa da 15 a 500 ms.

## What Changes
- Quando non c'e' posto, uno `start max` di una func del modulo con argomenti semplici e' un test e una chiamata: circa 60 ns interpretato, 1-2 ns in C++ (misure del prototipo).
- `native auto` traduce `start max`, `Result()` e `Join()` quando il thread sta in una variabile locale usata solo per questo. L'oggetto `thread` nasce solo se parte un thread vero.
- I thread di `start max` si riusano, come quelli di `start pool`.
- Dopo un lavoro piu' breve di 0,1 ms il posto resta chiuso per 4 ms: uno `start max` puo' quindi girare sul posto anche se un posto e' libero. E' l'unica regola che cambia.
- `Result()` e `Join()` su un thread in corso non fermano piu' gli altri, se l'attesa e' breve.
- **BREAKING** Interfaccia delle librerie alla versione 7: quelle `native auto` si ricompilano con `cpl2-comp --build` (deciso dal proprietario, 2026-12-31). Quelle scritte a mano, versione 1, continuano a funzionare.
- Sintassi, p-code e messaggi non cambiano.

## Impact
- Spec: `threads`, `native-translation`, `native-libraries`.
- Corretto strada facendo: il compilatore non azzerava due campi del suo stato e con piu' sorgenti poteva fermarsi.
- Codice: `turni.cpp`, `interpreter.cpp`, `pcodeinterp.h`, `oggetti.cpp`, `libreria.cpp`, `traduci.c`, `misto.c`, `cpl2_native.h`, `cpl2_auto.h`. Nessun pcode nuovo; grammatica e `verify` come sono.
- Fuori da qui: tradurre in C++ `start` e `start pool`, contenitori e oggetti fra gli argomenti in C++, scegliere la soglia da soli.
