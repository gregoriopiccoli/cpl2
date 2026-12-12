# Proposal

## Why

Oggi l'unico modulo scritto in C++ è `builtin`: i suoi built-in (`typecheck`, `At`, `RAt`) sono
sempre visibili da ogni contesto. Servono anche moduli nativi che un programma usa solo se li
importa esplicitamente, per non riempire lo spazio dei nomi di tutti con funzioni di nicchia. Il
primo è `time`: `Date()` per la data corrente e `Milliseconds()` per misurare i tempi di
esecuzione.

## What Changes

- Un modulo nativo è un insieme di built-in registrati in C++ sotto un nome di modulo, non in
  `theBuiltIn`. `import <nome>` lo carica come un modulo `.pcd`: crea il simbolo del modulo
  nell'importatore e `<nome>.<funzione>(...)` lo chiama. Senza `import` i suoi nomi non sono
  visibili.
- Un `import` il cui nome locale esiste già nell'importatore (anche lo stesso modulo importato
  due volte) è l'errore `name already in context`. È già il comportamento del codice; la spec
  `interpreter-modules` diceva invece "first-wins, nessun errore" e viene allineata.
- Un modulo nativo ha la precedenza su un file `.pcd` con lo stesso nome: `import time` non
  cerca `time.pcd`.
- I nomi di un modulo nativo non si assegnano: `time.Date := 5` è un errore runtime.
- Nuovo modulo `time`:
  - `Date(not bool utc:=false)` restituisce la data corrente come `date`: quella del fuso locale,
    oppure quella UTC con `utc:=true`;
  - `Milliseconds()` restituisce un `int`: i millisecondi trascorsi dall'avvio del processo, da un
    orologio monotono (bastano per circa 24,8 giorni, poi il valore supera il massimo di un `int`).
- **BREAKING** La stampa di un built-in nomina sempre il suo modulo, come una func pcode:
  `<func int builtin.At(...) -- built-in>`, `<func date time.Date(not bool utc:=false) -- built-in>`.
  `builtin` è solo il nome stampato: nel sorgente i built-in restano nomi semplici, e
  `builtin.At` non è un riferimento valido. I messaggi d'errore dei built-in restano col nome
  semplice (`At: ...`, `Date: ...`).
- **BREAKING** `time` non è più una parola riservata: il tipo `time`, non ancora implementato, ora
  si scrive `clocktime` (già fatto in `parser.c`). Così `import time` e `time.Date()` compilano.
- Fuori perimetro: `from time import Date` (`from` non è implementato), moduli nativi con nomi
  puntati, variabili o costanti esportate da un modulo nativo, altre funzioni di tempo.

## Capabilities

### New Capabilities

- `native-modules`: moduli scritti in C++ caricati da `import`: visibilità solo dopo l'import,
  precedenza sui file `.pcd`, nomi non assegnabili.
- `time-module`: il modulo nativo `time` con `Date` e `Milliseconds`, e la parola `time` libera
  dal lexer.

### Modified Capabilities

- `builtin-functions`: la stampa della firma nomina il modulo (`builtin.` per quelli sempre
  presenti).
- `this-module`: lo scenario che stampa `thismodule.typecheck` passa a `builtin.typecheck`.
- `qualified-access`: lo scenario che stampa `modq.typecheck` passa a `builtin.typecheck`.
- `interpreter-modules`: doppio import e due moduli con lo stesso nome locale diventano l'errore
  `name already in context` (era scritto "first-wins, nessun errore", mai stato vero).

## Impact

- `interpreter.cpp`: registro dei moduli nativi, nuova macro di chiusura per registrare un
  built-in in un modulo, contesto del modulo nativo, `sys::loadModule` che lo consulta prima del
  file, nome del modulo in `cppFunc::print()`, `BI_RIT_date`, le due funzioni di `time`.
- `parser.c`: `clocktime` al posto di `time` (già modificato).
- Test: nuovi fixture per `time` (solo invarianti: l'output cambia a ogni esecuzione), stampe
  aggiornate in `test/at.*`, `test/typecheck_builtin.*`, `test/thismodule.*`,
  `test/qualified_cache.out`, `test/nomi_bloccati.out`, `test/tm_uso.out`.
- `AGENTS.md`: moduli nativi, modulo `time`, stampa dei built-in, `clocktime`.
- Nessun p-code nuovo, nessun cambiamento alla grammatica `cpl2.gram` né al formato `.pcd`.
