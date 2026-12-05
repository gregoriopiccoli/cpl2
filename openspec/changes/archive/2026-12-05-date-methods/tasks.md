# Tasks

## 1. Calendario e registro

- [x] 1.1 Scrivere `giorniDaCivile`/`civileDaGiorni` e la costruzione controllata del risultato (design D1, D3), `P_NOTDATE` e `BI_SELF_date` (D4), `dateObj::load`/`store` (dichiarazioni in `basetypes.h`); verificare con `make` e `./runtest` (80 superati)

## 2. Metodi e MakeDate

- [x] 2.1 Scrivere in `NATIVE_METHODS(date)` `Year`, `Month`, `Day`, `DayOfWeek`, `DayOfYear`, `IsLeapYear`, `DaysInMonth`, `AddDays`, `AddMonths`, `AddYears` (D2), `DaysTo`, `StartOfMonth`, `EndOfMonth`; verificare a mano ogni scenario di `date-methods` su variabili, e confrontare `AddDays`/`DaysTo`/`DayOfWeek` con un riferimento esterno (per esempio Python `datetime`) su qualche migliaio di date casuali fra 0001 e 9999
- [x] 2.2 Scrivere il built-in `MakeDate` (D5); verificare gli scenari di `builtin-functions` relativi

## 3. Letterale data

- [x] 3.1 In `cpl2.gram` aggiungere `ref ::= DATE_CONST DOT ID` (D6) e rigenerare `cpl2.c`/`cpl2.h` con `lemon` (exit 0, nessun conflitto); verificare con `make`, `? #2026/10/11#.Year()` e `#2026-02-30#.Year()` (errore di compilazione, exit diverso da 0)

## 4. Fixture e documentazione

- [x] 4.1 Creare `test/date_methods.cpl` + `.out` (scenari che stampano, `MakeDate`, firme) e `test/date_methods_err.cpl` compile-only con gli errori in commento; verificare con `make && ./runtest` e lanciando a mano ogni riga d'errore con `./interpreter -c`
- [x] 4.2 In `AGENTS.md` documentare i metodi di `date`, `MakeDate`, l'algoritmo civile e l'intervallo; verificare con `grep -n 'NATIVE_METHODS(date)\|MakeDate' AGENTS.md`

## Workflow follow-up

- Archiviare la change creando la spec `date-methods` e aggiungendo il requisito di `MakeDate` in `openspec/specs/builtin-functions/spec.md`.
- `Format(pattern)` in una change successiva.
