# Tasks

## 1. Decisioni
- [x] 1.1 D1, D2 (nomi), D4 confermate dal proprietario (2026-12-27)
- [x] 1.2 D6 (`"timer"` da `term.Key`) confermata dal proprietario

## 2. Ora e attesa
- [x] 2.1 `ClockTime`, `DateTime`, `Seconds`, `Sleep` in `interpreter.cpp`, `testiFirme`, `nativi/time.cpl`
- [ ] 2.2 Windows: gli stessi rami di `Date` (scritti con le funzioni di prima, mai compilati la')

## 3. Timer
- [x] 3.1 La classe nel p-code interno, caricata alla prima lettura di `time.Timer` (D5)
- [x] 3.2 L'elenco dei timer accesi: scadenze, ordine, rientro, `at`, `once` (D3, D4); svuotato a fine programma e a ogni giro di `-b`
- [x] 3.3 `Sleep`, `term.Key`, `ipc.Serve` (D1, D6); `lib/tui.cpl`
- [x] 3.4 Descrizioni: `event` in una classe di un modulo interno (`parser.c`, `nativi_test.sh`)

## 4. verify
- [x] 4.1 La classe `time.Timer` e il suo evento; effetti di `Sleep` e `Key` (D7)

## 5. Prove
- [x] 5.1 `test/time_timer.cpl` con tolleranza sui tempi, errori a runtime, `Clone`, `Save`/`Retrieve`
- [x] 5.2 `term_test.sh`, `tui_test.sh`, `ipc_test.sh`: un timer durante le attese
- [x] 5.3 Interprete che raccoglie a ogni allocazione: un timer senza variabili continua a scattare
- [x] 5.4 `test/verifica/timer.cpl`; tutte le suite; callgrind solo all'avvio

## 6. Documentazione
- [x] 6.1 `docs/orologio con tui.cpl` con `time.DateTime` e un `Timer` per la sveglia, provato in uno pseudo-terminale
- [x] 6.2 `docs/moduli in cpl2.md`, `docs/eventi in cpl2.md`, `docs/term in cpl2.md`, `docs/tui in cpl2.md`, `docs/verify in cpl2.md`, `cpl2 per LLM`, `AGENTS.md`
