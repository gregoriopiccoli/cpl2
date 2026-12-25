## Why

Una sequenza calcolata un elemento alla volta, anche infinita, oggi si scrive con una classe che tiene a mano lo stato fra una chiamata e l'altra. Con `yield`
lo stato e' il punto in cui il corpo e' fermo. I generatori sono anche il primo passo per le catene parallele (`parllelism.cpl` 11): ogni stadio di una catena e'
un generatore. Non servono thread: gira sempre un codice solo.

## What Changes

- `func int pari() generator`: la chiamata non esegue il corpo, da' un valore di tipo `generator[int]`. Nel corpo `yield <espressione>` consegna un elemento e
  sospende.
- Si consuma con `for each` (con `while` e `until` per quelli infiniti), nelle comprensioni, o a mano con `g.Next()`, `g.Eof()`, `g.Close()`.
- Nuovo tipo `generator[T]`.
- `generator` e `yield` diventano parole riservate.
- `verify` considera codice sconosciuto quello che un generatore esegue fra un elemento e l'altro.

## Capabilities

### New Capabilities
- `generators`: dichiarazione, `yield`, tipo e metodi

### Modified Capabilities
- `foreach-statement`: i generatori fra le collezioni
- `generic-inference`: dedurre `T` da un `generator[T]`
- `contract-verifier`: gli effetti di un `for each` su un generatore
- `native-translation`: un generatore non si traduce

## Impact

`cpl2.gram`, `parser.c`, `pcodes.*`, `pcodeinterp.h`, `interpreter.cpp`, `domande.c`, `traduci.c`, `misto.c`, `verify.cpp`, `elaborate.cpp`, prove e manuali. Tre pcode nuovi
(`GENERATOR_TYPE`, `GENERATOR`, `YIELD`), nessun cambio di versione: i `.pcd` di prima non li contengono. Un sorgente che usa `generator` o `yield` come nome non si
compila piu' (nessuno nel progetto).
