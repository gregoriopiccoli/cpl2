# Proposta: interi senza trabocco

## Why

Dopo `interi-64-bit` un `int` di cpl2 è a 64 bit e trabocca in silenzio, facendo il giro:
`9223372036854775807 + 1` stampa `-9223372036854775808`. Un letterale oltre il massimo satura
(`strtoll`) senza nessun messaggio.

Il verificatore formale previsto (change `verificatore-contratti`) ha bisogno di una semantica
precisa. È stata scelta questa: un'operazione intera il cui risultato non sta in 64 bit è un
**errore a runtime**, come già la divisione per zero. Così il verificatore ragiona in aritmetica
intera lineare, che è veloce e decidibile. Ogni operazione dà un obbligo "non trabocca", e quando
l'obbligo è dimostrato il controllo potrà sparire nel p-code congelato.

## What Changes

- **BREAKING** — `+`, `-`, `*` fra interi e il meno unario su un intero, se il risultato esce da
  `-9223372036854775808..9223372036854775807`, interrompono il programma con l'errore runtime
  `integer overflow`.
- **BREAKING** — `INT_MIN / -1` e `INT_MIN div -1` danno `integer overflow` invece di fare il giro.
  `INT_MIN mod -1` resta `0`, che è il risultato matematico.
- Un `for` il cui passo porterebbe la variabile fuori dall'intervallo si ferma con
  `integer overflow` al `FOR_NEXT` (`for i := 9223372036854775806 to 9223372036854775807`). Oggi
  gira all'infinito.
- **BREAKING** — Il compilatore rifiuta un letterale intero che non sta in un `int`:
  `integer constant out of range: 99999999999999999999`, contato nel codice d'uscita. L'unica
  eccezione è `9223372036854775808` come operando del meno unario (`-9223372036854775808`, anche in
  `case`), che diventa `INT_CONST -9223372036854775808` senza `UMINUS`.
- L'interprete rifiuta al caricamento un `INT_CONST` fuori intervallo scritto a mano
  (`<file> has errors!`).
- Le operazioni miste con un float non cambiano.

## Capabilities

### New Capabilities

- `integer-overflow`: l'aritmetica intera a 64 bit senza giro (errore `integer overflow`) e
  l'intervallo dei letterali interi.

### Modified Capabilities

- `interpreter-pcodes`: il requisito "Overflow della divisione intera" passa dal giro all'errore.
- `integer-width` (da `interi-64-bit`): il requisito "Il giro a 64 bit è definito" sparisce,
  sostituito da `integer-overflow`.

## Impact

- `basetypes.cpp`: `plus`, `minus`, `mult`, `uminus`, `quozienteIntero` con
  `__builtin_*_overflow` sugli `int64_t`. Il percorso caldo (`p_plus`... in `run()`) chiama gli
  stessi metodi.
- `interpreter.cpp`: `INT_CONST` al caricamento con `strtoll`, `errno` e controllo della fine.
- `parser.c`/`cpl2.gram`: controllo dei letterali e ripiegamento di `-9223372036854775808` in
  espressioni e `case`.
- `test/int_div.cpl`/`.out` e `test/int64.cpl`/`.out` (i casi del giro), nuova fixture
  `test/int_overflow.cpl`; `AGENTS.md`.
- Prestazioni: un salto in più per operazione; `fib(22)` misurato con callgrind prima e dopo.
- Dipende da `interi-64-bit`, da applicare e archiviare prima.
