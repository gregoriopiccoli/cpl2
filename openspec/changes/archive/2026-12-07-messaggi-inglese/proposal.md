# Proposta: tutti i messaggi in inglese

## Why

I messaggi del compilatore sono gia' in inglese, quelli dell'interprete e degli strumenti no: un
errore di sintassi esce in inglese e un errore a runtime in italiano (`i: il valore a non e'
compatibile con il tipo int`), e lo stesso programma mescola le due lingue anche dentro un solo
messaggio (`parameter 'x' not found calling p` accanto a `senza Init il costruttore non accetta
parametri`). Una lingua sola, l'inglese, rende i messaggi coerenti e leggibili da chiunque.

## What Changes

- **BREAKING** I circa 125 messaggi italiani dell'interprete passano in inglese: errori a runtime
  (`integer division by zero`, `value a is not compatible with type int`, `index 5 out of range`,
  `class m.C: Init must be a proc`, `spread: 3 is not an array, a tuple or a dict`, ...), messaggi
  di `--jit`, testo d'uso e descrizioni delle opzioni, etichette delle misure di `--test`.
- `runtest` (`PASSED`/`FAILED`, riepilogo `runtest: N passed, M failed`, differenze, errori) e
  `asm` (l'unico messaggio italiano) passano in inglese; `cli.c` usa `<value>` nel testo d'uso.
- Il compilatore non cambia: e' gia' tutto in inglese.
- Restano in italiano i commenti del codice, i nomi interni e il testo che un programma scrive
  (stringhe stampate, messaggi di `raise`/`assert`/`pre`/`post`, il `"NON FALLITO"` delle fixture).
- Gli `.out` delle fixture e le spec che citano i messaggi si aggiornano; `AGENTS.md` pure.

## Capabilities

### New Capabilities

- `message-language`: tutti i messaggi degli strumenti sono in inglese.

### Modified Capabilities

I 73 requisiti di 38 spec che citano un messaggio italiano, con il testo del messaggio tradotto
secondo la tabella di `design.md` (solo il testo fra backtick, la prosa delle spec resta in
italiano): `argument-spread`, `array-methods`, `assert-statement`, `assume-statement`, `builtin-functions`, `builtin-methods`, `class-accessors`, `class-special-methods`, `compiler-cli`, `date-methods`, `datetime-methods`, `datetime-types`, `dict-methods`, `enum-types`, `error-type`, `exceptions`, `function-contracts`, `indexed-access`, `interpreter-cli`, `interpreter-contexts`, `interpreter-modules`, `interpreter-pcodes`, `jit-compilation`, `local-variable-access`, `native-modules`, `qualified-access`, `reference-parameters`, `runtime-errors`, `string-methods`, `test-suite`, `this-keyword`, `this-module`, `time-module`, `tuple-methods`, `type-alias`, `type-checking`, `variadic-parameters`, `with-types`.

## Impact

- `interpreter.cpp`, `basetypes.cpp`: i testi dei messaggi (nessuna logica cambia).
- `runtest.c`, `asm.c`, `cli.c`: i testi.
- `test/*.out` (circa 30), i commenti delle fixture `_err` che citano lo stderr atteso.
- `AGENTS.md`: i messaggi citati; la frase "the error messages around it stay in Italian".
