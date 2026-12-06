## Why

`datetime` e `clocktime` sono parole riservate e tipi della grammatica, ma i loro letterali non
esistono e i p-code `DATETIME_CONST`, `TIME_CONST`, `DATETIME_TYPE`, `TIME_TYPE` finiscono in
`pcode not implemented`. `datetime.cpl` descrive le forme volute; questo cambiamento le rende
eseguibili, come gia' fatto per `date` (prima letterali e tipo, i metodi dopo).

## What Changes

- Letterali `#...#`: una data, un'ora, oppure data + separatore + ora, ciascuna parte nelle sue
  forme. Ora: `HH:MM`, `HH:MM:SS`, `HH:MM:SS.mmm` e le compatte `HHMM`, `HHMMSS`,
  `HHMMSS.mmm`; separatore fra data e ora uno spazio o `T`. Millisecondi sempre di tre cifre,
  solo dopo i secondi. Ore 00-23, minuti e secondi 00-59: `24:00` e `:60` sono rifiutati.
- Il compilatore emette la forma canonica di sole cifre: `TIME_CONST HHMMSSmmm` (9 cifre),
  `DATETIME_CONST YYYYMMDDHHMMSSmmm` (17 cifre); `DATE_CONST` non cambia. Errori: `ora non
  valida: <letterale>`, `data e ora non valida: <letterale>`, contati nel codice d'uscita.
- Valori immutabili `clocktime` (millisecondi del giorno) e `datetime` (millisecondi dal
  1970-01-01), costruiti una volta al caricamento. Stampa `1961-05-16 10:23:15` e `10:00:23`,
  con `.mmm` solo se diversi da zero.
- I sei confronti in ordine cronologico fra valori dello stesso tipo; `date` e `datetime` si
  confrontano fra loro in entrambi gli ordini con la data a mezzanotte. `clocktime` con
  qualunque altro tipo, e gli operatori aritmetici, sono errori runtime.
- I tipi `datetime` e `clocktime` nel check di tipo (`--typecheck`) e in `is`, come `date`;
  nessuna promozione `date` -> `datetime` nelle assegnazioni.
- Non inclusi: metodi, `Format`, `time.Now()`, `MakeDateTime`/`MakeClockTime`, tipi di
  parametro dei built-in.

## Capabilities

### New Capabilities

- `datetime-types`: letterali, valori, stampa, confronti e tipi `datetime` e `clocktime`.

### Modified Capabilities

- `date-type`: un confronto fra una data e un `datetime` non e' piu' un errore.

## Impact

- `parser.c`: riconoscimento e validazione dei letterali (generalizza `dateLetterale`/
  `emitDateConst`). Nessun cambiamento a lexer e grammatica.
- `basetypes.h`, `interpreter.cpp`: `datetimeObj`, `clocktimeObj`, i due tipi singleton, i
  quattro `case` in `makePCode`, i rami di `tipoCompatibile`/`tipoIs`, i confronti di `dateObj`.
- Fixture nuove; `AGENTS.md`.
