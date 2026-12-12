# Proposal

## Why

Le stringhe hanno solo operatori e due funzioni libere (`At`, `RAt`): per prendere una parte di
una stringa non c'è niente, e `s.Left(3)` compila ma fallisce con `load not implemented`. Le
operazioni sulle stringhe si scrivono naturalmente come metodi del valore (`"pippo".Left(3)`), e
lo stesso meccanismo servirà domani ad altri tipi (array, date). Oggi poi `At`/`RAt` contano
byte: con una lettera accentata l'indice non corrisponde ai caratteri che l'utente vede.

## What Changes

- **Metodi built-in per tipo**: un registro generico, indicizzato dal tipo, di built-in scritti in
  C++ che si chiamano su un valore (`s.Left(3)`). Il nome letto su un valore dà il metodo legato
  al valore, che si chiama con il protocollo dei built-in (posizionali e per nome, default, check
  di tipo sempre acceso) ed è anche un valore (`var any f := s.Left`). Si dichiarano con le
  stesse macro dei built-in, fra `NATIVE_METHODS(<tipo>)` e `END_NATIVE_METHODS`.
- **Metodi di `str`**: `Left(count)`, `Right(count)`, `Substr(start, count)`, `Len()`, `Upper()`,
  `Lower()`, `Trim()`, `At(find, occurrence:=1)`, `RAt(find, occurrence:=1)`. Contano caratteri
  UTF-8, indici da 0; `Upper`/`Lower` convertono ASCII e Latin-1; argomenti negativi e stringhe
  UTF-8 non valide sono errori a runtime.
- **Ricevente letterale**: `"pippo".Left(3)` e `(a+b).Left(3)` diventano sintassi valida (due
  regole nuove di `ref` in `cpl2.gram`, nessun conflitto lemon).
- **BREAKING** (solo testi non ASCII): le funzioni libere `At` e `RAt` restituiscono un indice in
  caratteri UTF-8 invece che in byte; per le stringhe ASCII il risultato non cambia.

## Capabilities

### New Capabilities

- `builtin-methods`: il registro dei metodi built-in per tipo, la lettura di un metodo da un
  valore, il metodo legato (chiamata, stampa, uso come valore) e gli errori (metodo inesistente,
  assegnazione).
- `string-methods`: i metodi del tipo `str`, il conteggio in caratteri UTF-8, la conversione
  Latin-1 e il ricevente letterale (`"..."` e `(expr)`) nella sintassi.

### Modified Capabilities

- `builtin-functions`: `At` e `RAt` restituiscono indici in caratteri UTF-8 e rifiutano stringhe
  UTF-8 non valide.

## Impact

- `interpreter.cpp`: registro dei metodi, oggetto del metodo legato, `strObj::load`/`store`,
  macro `NATIVE_METHODS`/`END_NATIVE_METHODS` e `RETURN_STR`, funzioni UTF-8/Latin-1, `At`/`RAt`.
- `basetypes.h`: le dichiarazioni di `load`/`store` in `strObj`.
- `cpl2.gram` e i generati `cpl2.c`/`cpl2.h`: le due regole del ricevente.
- `test/`: nuove fixture `str_methods` e `str_methods_err`, un caso accentato in `at`.
- `AGENTS.md`: i metodi built-in e il ricevente letterale.
- Nessun nuovo pcode, nessun cambiamento del formato `.pcd`.
