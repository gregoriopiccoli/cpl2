## Why
I thread di cpl2 vanno a turno: due calcoli durano quanto uno dopo l'altro. Un prototipo (2026-12-31, `prototipo.patch`) li fa girare insieme senza cambiare il linguaggio. Con 8 thread i calcoli vanno 5 volte piu' veloci, i programmi con molti oggetti, stringhe e dict 3,4-3,6 volte; una coda con `own ... when` passa da 2,46 s a 0,10. `thread_test.sh` passa tutta.

## What Changes
- I thread eseguono p-code **insieme**, uno per core. Il turno sparisce: un modo solo, senza opzioni.
- `own` e i canali hanno lucchetti propri: chi non si contende niente non si ferma.
- Il GC ferma tutti i thread per marcare; poi ognuno libera i propri oggetti.
- **BREAKING**: l'ordine di quello che fanno due thread che non si aspettano (le stampe, per esempio) non e' piu' prevedibile. Il testo di un singolo `?` resta intero.
- Una func con il corpo C++ scritto a mano: una alla volta per libreria, cosi' le librerie di oggi restano corrette.
- **BREAKING**: le librerie `native auto` gia' compilate si rifiutano e si ricompilano con `cpl2-comp --build` (deciso dal proprietario, 2026-12-31); senza, girano i corpi cpl2.
- Sintassi, regole di `own`, cessione, canali, errori e p-code non cambiano.

## Impact
- Spec: `threads`, `shared-variables`, `object-handover`, `native-libraries`, `native-translation`.
- Codice: `gc.h`, `gccommon.h`, `basetypes.*`, `interpreter.cpp`, `turni.cpp`, `attesa.h`, `sistema.cpp`, `rete.cpp`, `oggetti.cpp`, `cpl2_oggetti.h`, `misto.c`. Compilatore e `verify` non cambiano nelle regole.
- Interfaccia nativa: versione 6 per ogni modulo con `native auto`; la 1 resta valida.
- Costo senza thread, misurato alla fine: `fib` +4,4% di istruzioni, metodi +2%, variabili di modulo +1,5%, array -5%.
- Fuori da qui: fermare un thread, tempi massimi, raccolta del GC in parallelo, `import`, `term`, `ipc` e `Timer` fuori dal principale.
