# Proposal

## Why

Una data oggi si può solo scrivere come letterale, ottenere con `time.Date()`, stampare e
confrontare: non se ne leggono le parti, non si sposta di giorni o mesi, non si misura la
distanza fra due date e non si costruisce da tre interi calcolati. Il registro dei metodi
built-in (già usato da `str`, `array`, `dict`, `tuple`) permette di aggiungere queste operazioni
come metodi del valore.

## What Changes

- **Metodi di `date`** (la data è immutabile: i metodi di calcolo restituiscono una data nuova):
  - parti: `Year()`, `Month()`, `Day()`, `DayOfWeek()` (ISO: 1 = lunedì … 7 = domenica),
    `DayOfYear()`, `IsLeapYear()`, `DaysInMonth()`;
  - calcolo: `AddDays(days)`, `AddMonths(months)` e `AddYears(years)` (un giorno che non esiste
    nel mese d'arrivo diventa l'ultimo del mese), `DaysTo(other)`, `StartOfMonth()`,
    `EndOfMonth()`.
- Un risultato fuori dall'intervallo dei letterali (anni 0000–9999) è un errore a runtime.
- **Built-in `MakeDate(year, month, day)`**: costruisce una data da tre interi, errore se la
  data non è valida.
- **Ricevente letterale**: `#2026-10-11#.Year()` (una regola `ref`, nessun conflitto lemon).
- Fuori ambito: `Format(pattern)` (una change successiva), aritmetica con gli operatori.

## Capabilities

### New Capabilities

- `date-methods`: i metodi del tipo `date`, la regola di fine mese, l'intervallo valido, il
  letterale data come ricevente.

### Modified Capabilities

- `builtin-functions`: aggiunge il built-in `MakeDate`.

## Impact

- `interpreter.cpp`: `NATIVE_METHODS(date)`, `dateObj::load`/`store`, `P_NOTDATE`, le funzioni di
  calendario (giorni dall'epoca), `MakeDate`.
- `basetypes.h`: le dichiarazioni di `load`/`store` in `dateObj`.
- `cpl2.gram` e il generato `cpl2.c`: la regola del letterale data.
- `test/`: fixture `date_methods` e `date_methods_err`.
- `AGENTS.md`.
