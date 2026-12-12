# Proposal

## Why

Oggi ogni errore a runtime termina il programma: non c'è modo di prenderlo, di segnalarne uno
proprio o di eseguire codice di pulizia comunque. La grammatica ha già `try`/`catch`/`finally` e
`raise`, ma `TRY` e `RAISE` sono pcode non implementati e il `catch` emette un `COMMENT`.

## What Changes

- `try ... catch (T e) ... finally ... end`: i `catch` si provano in ordine, vince il primo il cui
  tipo contiene il valore dell'eccezione (regole di `is`); `finally` si esegue sempre, all'uscita
  normale, dopo un `catch` e quando l'eccezione non è presa o nasce in un `catch` (poi la rilancia).
  Un'eccezione nel `finally` sostituisce quella in sospeso. Almeno un `catch` o un `finally`.
- La variabile del `catch` è dichiarata dal `catch` stesso, con il tipo del `catch`.
- `raise(valore)` e `raise(valore, messaggio)` lanciano **qualsiasi valore** (stringa, istanza,
  enum, ...) con un messaggio opzionale; `raise` senza argomenti, ammesso solo dentro un `catch`,
  rilancia l'eccezione corrente. **BREAKING** (sintassi mai eseguibile): la forma `raise(e, )`
  diventa `raise(e, msg)`.
- Nuovo tipo base **`error`** (nome predefinito, come i built-in): ogni eccezione in volo è un
  `error` con `Value()`, `Message()`, `Module()`, `Line()`. Gli errori a runtime (`divisione intera
  per zero`, `name not found`, `pre fallita`, ...) sono `error` senza valore. `catch (error e)`
  prende tutto e lega l'`error`; `catch (T e)` con un altro tipo lega il valore lanciato (per un
  errore a runtime il valore è l'`error` stesso, quindi lo prende solo `error` o `any`).
- Un'eccezione non presa si riporta come oggi: `<modulo>:<riga>: <messaggio>` su stderr, exit 1;
  per un `raise` la posizione è quella del `raise` e il messaggio è quello dato o il `print()` del
  valore.
- Nessun costo sulle esecuzioni che non usano `try`.

## Capabilities

### New Capabilities
- `exceptions`: `try`/`catch`/`finally`, `raise`, propagazione attraverso le chiamate, eccezioni non
  prese, errori di compilazione.
- `error-type`: il tipo `error` e i suoi metodi.

### Modified Capabilities
<!-- nessuna: gli errori a runtime non presi si riportano come prima -->

## Impact

- `cpl2.gram`: etichette di `try`/`catch`/`finally`, `raise(e, msg)`; rigenerare `cpl2.c`/`cpl2.h`.
- `parser.c`: variabile del `catch` nello scope, controlli `try` vuoto e `raise` nudo fuori da un
  `catch`.
- `pcodes.h`/`pcodes.c`: `ENDTRY` (133), `ENDCATCH` (134), `FINALLY` (135), `ENDFINALLY` (136),
  `MAX_PCODE` 136; `TRY`, `CATCH`, `RAISE` esistenti.
- `interpreter.cpp`, `pcodeinterp.h`: `TRY` esegue corpo e catch in un `ciclo()` annidato dentro un try C++,
  `eccezioneCpl`, `erroreObj` e `theErrorType`, metodi nativi di `error`, `makeProcOrFunc` (la
  variabile del `catch` nel layout), `main` (eccezione non presa).
- `AGENTS.md`: pcode implementati 117 -> 124 su 136, paragrafo sulle eccezioni.
- Fixture `test/eccezioni.cpl`/`.out`, `test/eccezioni_err.cpl`.
