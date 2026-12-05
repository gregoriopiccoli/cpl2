# Design

## Context

- `dateObj` (`basetypes.h`) tiene `anno`, `mese`, `giorno`; le costanti `DATE_CONST` sono
  condivise, quindi una data non si modifica mai. La validazione di calendario è
  `dateValidaYmd()` (`interpreter.cpp`); il compilatore ha la sua (`emitDateConst`).
- Il registro dei metodi built-in serve già `str`, `array`, `dict`, `tuple`: un tipo nuovo
  richiede `BI_SELF_<tipo>` e gli override di `load`/`store`.
- Le macro dei built-in conoscono `date` come ritorno (`BI_RIT_date`) ma non come parametro.

## Goals / Non-Goals

**Goals:**
- Metodi di calendario esatti su tutto l'intervallo 0000–9999, uguali su ogni piattaforma.

**Non-Goals:**
- `Format(pattern)`, parsing da stringa, aritmetica con gli operatori (`d + 1`), ore e fusi
  orari.

## Decisions

**D1 — Giorni dall'epoca con l'algoritmo civile, scritto a mano.** Due funzioni,
`giorniDaCivile(y,m,d)` e `civileDaGiorni(n,y,m,d)` (l'algoritmo di Howard Hinnant per il
calendario gregoriano proleptico, solo aritmetica intera), convertono una data in un numero di
giorni e viceversa. `AddDays`, `DaysTo`, `DayOfWeek` e `DayOfYear` passano da lì.
- *Alternativa scartata:* `std::chrono::year_month_day` (C++20). Il progetto compila con lo
  standard di default del compilatore e deve restare portabile a MinGW: l'algoritmo è venti
  righe e non dipende da niente.
- *Alternativa scartata:* `mktime`/`tm`. Dipende dal fuso orario e dall'ora legale, e non copre
  l'anno 0.

**D2 — Mesi e anni senza passare dai giorni.** `AddMonths` calcola il mese assoluto
(`anno*12 + mese-1 + months`), ne ricava anno e mese con divisione intera verso il basso
(i mesi negativi oltre l'anno inclusi) e limita il giorno a quelli del mese d'arrivo.
`AddYears(n)` è `AddMonths(12*n)` con lo stesso limite, quindi il 29 febbraio va al 28.
Gli argomenti si calcolano in `long long` per non traboccare con valori grandi.

**D3 — Intervallo controllato su ogni data prodotta.** Una funzione comune costruisce il
`dateObj` del risultato e lancia `<metodo>: data fuori dall'intervallo 0000-9999` se l'anno è
fuori: ogni data che esiste resta scrivibile come letterale.

**D4 — `NATIVE_METHODS(date)` e `P_NOTDATE`.** `BI_SELF_date` dà `const dateObj*` (i metodi non
modificano). `bi_notdate`: tipo cpl2 `notType(theDateType)`, tipo C++ `const dateObj*`.
`dateObj::load`/`store` come gli altri tipi (`date: method '<nome>' not found`,
`date: i metodi non si assegnano`).

**D5 — `MakeDate` è un built-in libero.** Non c'è un ricevente da cui partire, quindi sta in
`theBuiltIn` accanto ad `At`. Usa `dateValidaYmd` più il controllo dell'anno; il messaggio
riporta i tre interi così come sono arrivati (`2026-2-30`), perché un mese 13 o un giorno
negativo non hanno una forma con gli zeri.

**D6 — Letterale data come ricevente.** `ref ::= DATE_CONST DOT ID` emette il letterale con
`emitDateConst` (stessa validazione e stesso conteggio d'errore del letterale da solo) e poi
`LOADX`. Provata su una copia di `cpl2.gram`: lemon esce con 0, nessun conflitto.

## Risks / Trade-offs

- [`DayOfWeek` ISO e non 0 = domenica] → scelta esplicita dell'utente, scritta nella spec.
- [Il parametro di `AddDays` è un `int`: spostamenti oltre ~5,8 milioni di anni] → escono
  comunque dall'intervallo e danno l'errore di D3, perché il calcolo è in `long long`.
