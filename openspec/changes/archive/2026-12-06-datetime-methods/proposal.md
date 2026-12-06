## Why

`datetime` e `clocktime` hanno letterali, stampa, confronti e tipi, ma nessun metodo: non si
legge l'ora di un istante, non si sposta un'ora, non si formatta. `date` ha gia' tutto questo
(parti, `Add*`, `DaysTo`, `Format`, `MakeDate`); questo cambiamento porta lo stesso repertorio
ai due tipi nuovi e collega `date` e `datetime`.

## What Changes

- Metodi di `datetime`: `Year`, `Month`, `Day`, `Hour`, `Minute`, `Second`, `Millisecond`,
  `DayOfWeek` (ISO), `DayOfYear`, `IsLeapYear`, `DaysInMonth`; `Date()` e `Time()`; `AddDays`,
  `AddMonths`, `AddYears` (l'ora resta, il giorno inesistente diventa l'ultimo del mese),
  `AddHours`, `AddMinutes`, `AddSeconds`, `AddMilliseconds`; `DaysTo`, `SecondsTo`,
  `MillisecondsTo`; `Format(pattern:="YYYY-MM-DD HH:mm:ss")`. Risultati negli anni 0000-9999.
- Metodi di `clocktime`: `Hour`, `Minute`, `Second`, `Millisecond`; `AddHours`, `AddMinutes`,
  `AddSeconds`, `AddMilliseconds` con il giro della mezzanotte; `SecondsTo`, `MillisecondsTo`;
  `Format(pattern:="HH:mm:ss")`.
- Differenze troncate verso zero; un risultato che non sta in un `int` (32 bit) e' l'errore
  `<metodo>: risultato fuori dall'intervallo di int`.
- `Format` aggiunge ai token di `date` `HH`, `H`, `mm`, `m`, `ss`, `s`, `SSS`; stesse regole (il
  token piu' lungo, `[...]` letterale). `date.Format` non cambia.
- Su `date`: `WithTime(clocktime t)` -> `datetime` (senza argomento, mezzanotte).
- Built-in liberi `MakeDateTime(year, month, day, hour:=0, minute:=0, second:=0,
  millisecond:=0)` e `MakeClockTime(hour, minute:=0, second:=0, millisecond:=0)`.
- Non inclusi: `time.Now()`/`time.Clock()` (cambiamento separato), formato a 12 ore.

## Capabilities

### New Capabilities

- `datetime-methods`: i metodi di `datetime` e `clocktime`.

### Modified Capabilities

- `date-methods`: nuovo metodo `WithTime`.
- `builtin-functions`: nuovi built-in `MakeDateTime` e `MakeClockTime`.

## Impact

- `interpreter.cpp`: due blocchi `NATIVE_METHODS`, un metodo in quello di `date`, due built-in,
  i tipi di parametro e risultato delle macro (`P_NOTDATETIME`, `P_NOTCLOCKTIME`, `P_CLOCKTIME`,
  `BI_RIT_datetime`, `BI_RIT_clocktime`, `BI_SELF_datetime`, `BI_SELF_clocktime`),
  `formattaData` estesa ai token dell'ora.
- `basetypes.h`: `load`/`store` di `datetimeObj` e `clocktimeObj`.
- Fixture nuove; `AGENTS.md`.
