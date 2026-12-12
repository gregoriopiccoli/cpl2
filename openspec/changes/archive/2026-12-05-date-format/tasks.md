# Tasks

## 1. Format

- [x] 1.1 Estrarre `giornoSettimanaIso()` dal corpo di `DayOfWeek` (design D4) e aggiungere le tabelle dei nomi (D3); verificare con `make` e `./runtest` (82 superati, `date_methods` invariato)
- [x] 1.2 Scrivere `Format(P_STR_DEF(pattern, "YYYY-MM-DD"))` in `NATIVE_METHODS(date)` con la scansione di D1 e il `nil` di D2; verificare a mano ogni scenario dei tre requisiti nuovi di `date-methods`, i dodici mesi abbreviati e i sette giorni interi

## 2. Fixture e documentazione

- [x] 2.1 Creare `test/date_format.cpl` + `.out` (scenari che stampano, tutti i nomi) e aggiungere a `test/date_methods_err.cpl` il caso della `[` non chiusa e di un pattern non stringa; verificare con `make && ./runtest` e lanciando a mano le righe d'errore nuove
- [x] 2.2 In `AGENTS.md` documentare `Format` (token, testo, nomi, default) togliendo `Format(pattern)` dall'elenco di ciò che manca; verificare con `grep -n 'Format' AGENTS.md`

## Workflow follow-up

- Archiviare la change aggiungendo i requisiti in `openspec/specs/date-methods/spec.md`.
- `ParseDate` con lo stesso pattern in una change successiva.
