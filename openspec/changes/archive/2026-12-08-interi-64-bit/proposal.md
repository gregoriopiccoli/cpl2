# Proposta: interi a 64 bit

## Why

`int` è oggi un `int` C++ a 32 bit, e i limiti si vedono già:
- `time.Milliseconds()` non sta più in un `int` dopo circa 24,8 giorni;
- `SecondsTo` di un `datetime` si ferma oltre circa 68 anni, `MillisecondsTo` oltre circa 24,8
  giorni (`result out of int range`);
- `file.Size()` si ferma oltre 2 GB;
- le date lavorano già in `long long` e convertono a 32 bit solo all'uscita.

Con `interi-senza-trabocco` questi limiti diventeranno errori visibili anche nell'aritmetica. Un
secondo tipo `long` raddoppierebbe le regole (promozione, operazioni miste, typecheck, `is`,
built-in, verificatore) senza vantaggi di velocità: in cpl2 ogni intero è un oggetto sul heap, e
l'aritmetica a 64 bit costa come quella a 32 su ARM64 e x86-64. Quindi resta **un solo tipo
intero, `int`, a 64 bit**.

## What Changes

- **BREAKING** — `int` è un intero con segno a 64 bit:
  `-9223372036854775808..9223372036854775807`.
- Fino a `interi-senza-trabocco` l'aritmetica fa il giro a 64 bit, ora senza comportamento
  indefinito in C++ (conti in `uint64_t`). `INT_MIN / -1` è ancora `INT_MIN`, a 64 bit.
- I letterali interi si leggono a 64 bit (`strtoll` al caricamento). Il compilatore li passa già
  come testo.
- I parametri `int` dei built-in ricevono il valore a 64 bit. Ogni built-in controlla i propri
  intervalli (indici, conteggi, codici, giorni) senza troncare in silenzio: `Chr(4294967296)` è
  `Chr: invalid code: 4294967296`, `d.AddDays(9223372036854775807)` è `AddDays: date out of range
  0000-9999`.
- I risultati prima limitati non lo sono più: `time.Milliseconds()`, `SecondsTo`/`MillisecondsTo`
  (`result out of int range` sparisce: con le date in `0000-9999` ogni distanza sta in 64 bit),
  `file.Size()`.
- Con un float l'intero si converte in `double`, quindi oltre 2^53 perde precisione: è la regola
  già in uso, ora raggiungibile.

## Capabilities

### New Capabilities

- `integer-width`: l'intervallo di `int`, i letterali, il giro (provvisorio), i parametri dei
  built-in e la conversione verso float.

### Modified Capabilities

- `datetime-methods`: "Distanza fra istanti e fra ore", niente più `result out of int range`.
- `file-module`: "Exist e Size", niente più `Size: result out of int range`.
- `interpreter-pcodes`: "Overflow della divisione intera", il giro a 64 bit.

## Impact

- `basetypes.h`/`basetypes.cpp`: `intObj::value` diventa `int64_t`; `nuovoInt(int64_t)`; gli
  operatori, `quozienteIntero`, `restoIntero` e le operazioni con i float.
- `interpreter.cpp`:
  - `INT_CONST` (`strtoll`);
  - le macro dei built-in (`BI_CTIPO_bi_int` diventa `int64_t`);
  - ogni lettura di `intObj::value` verso un `int`/`size_t` C++ (indici, `for`, `Chr`, metodi di
    `str`/`array`/`date`/`datetime`/`clocktime`, `MakeDate`...);
  - `risultatoInt` e `Size`;
  - `time.Milliseconds()`.
- `test/int_div.cpl`/`.out`, `test/datetime_methods.cpl`/`.out` (i due casi `result out of int
  range`), nuova fixture `test/int64.cpl`; `AGENTS.md`.
- Memoria: invariata (`sizeof(intObj)` = 24 byte prima e dopo, misurato su un prototipo).
  Prestazioni: sul prototipo `fib(22)` +0,15% di `Ir` e un ciclo aritmetico +0,28%, tempo reale
  uguale; da rimisurare sulla versione completa.
- `interi-senza-trabocco` va aggiornata ai limiti a 64 bit e applicata dopo questa.
