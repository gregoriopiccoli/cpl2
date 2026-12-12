# Proposta: i built-in Asc e Chr

## Why

Le stringhe cpl2 non hanno sequenze di escape e non c'e' modo di passare da un carattere al suo codice
o viceversa: non si puo' scrivere un a capo, una tabulazione o un `\r` in una stringa costruita dal
programma, ne' ragionare sui codici dei caratteri.

## What Changes

- `Asc(text)`: il codice del **primo carattere** di `text`, come `int`. Per un carattere ASCII e' il
  codice ASCII (`Asc("A")` = 65); poiche' le stringhe sono UTF-8, per gli altri e' il code point
  Unicode (`Asc("è")` = 232), con la stessa decodifica di `At`/`Left`. I caratteri dopo il primo si
  ignorano.
- `Chr(code)`: la stringa di un carattere con quel codice (`Chr(65)` = `"A"`, `Chr(10)` = a capo,
  `Chr(232)` = `"è"` in UTF-8).
- Errori a runtime: `Asc: empty string`, `Asc: invalid UTF-8 string`, `Chr: invalid code: <n>` per un
  codice negativo, oltre `1114111` (`0x10FFFF`) o nell'intervallo dei surrogati (55296-57343).
- Sono built-in sempre visibili (in `builtin`), come `At` e `MakeDate`.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `builtin-functions`: due built-in nuovi, `Asc` e `Chr`.

## Impact

- `interpreter.cpp`: due `BUILTIN_FUNC` vicino ad `At`/`RAt`, che riusano `utf8Carattere`, piu' una
  codifica UTF-8 di un code point.
- Test: `test/asc_chr.cpl` + `.out`, errori in `try`/`catch`; `test/nomi_dict.out` cambia perche'
  `builtin.Dict` elenca anche `Asc` e `Chr`.
- `AGENTS.md`: l'elenco dei built-in.
