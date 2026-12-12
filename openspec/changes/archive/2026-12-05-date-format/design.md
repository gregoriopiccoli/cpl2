# Design

## Context

- I metodi di `date` stanno in `NATIVE_METHODS(date)` (`interpreter.cpp`); il giorno della
  settimana ISO si calcola nel corpo di `DayOfWeek` dai giorni dall'epoca (`giorniDaCivile`).
- Le macro dei built-in hanno `P_STR_DEF(nome, default)`: un parametro non passato vale il
  default, ma un `nil` esplicito resta `nil` (nel corpo è un `optional` vuoto).
- Le stringhe sono UTF-8 e i metodi di `str` le validano; i token del pattern sono tutti ASCII.

## Goals / Non-Goals

**Goals:**
- `Format` con i token della spec, nomi italiani, uguale su ogni piattaforma.
- Token scelti in modo che un futuro `ParseDate` possa usare lo stesso pattern al contrario.

**Non-Goals:**
- `ParseDate`, altre lingue, altri token, ore/minuti/secondi.

## Decisions

**D1 — Scansione per byte con il token più lungo.** Il pattern si legge byte per byte: a ogni
posizione si prova `YYYY`, `YY`, `MMMM`, `MMM`, `MM`, `M`, `DD`, `D`, `dddd`, `ddd` (in
quest'ordine, dal più lungo per ogni lettera); `[` copia fino alla `]` successiva (assente:
errore); ogni altro byte si copia. Il pattern non si valida come UTF-8: token e parentesi sono
ASCII, e in UTF-8 un byte ASCII non compare mai dentro un carattere multibyte, quindi i caratteri
non ASCII passano intatti byte per byte. Una `Y` isolata, `YYY` (che diventa `YY` + `Y`) e le
`d`/`dd` minuscole restano testo.
- *Alternativa scartata:* `strftime`. Dipende dal locale per i nomi e si comporta diversamente su
  Windows.

**D2 — Default e `nil`.** `P_STR_DEF(pattern, "YYYY-MM-DD")`: senza argomento il corpo riceve il
default; un `nil` esplicito arriva come `optional` vuoto e il corpo lo tratta come il default,
come chiede la spec.

**D3 — Nomi in due tabelle `static const char*`.** Mesi e giorni (da lunedì, indice
`DayOfWeek()-1`) scritti in UTF-8 nel sorgente; l'abbreviazione è il prefisso di tre caratteri,
che per tutti i nomi italiani sono ASCII (le lettere accentate stanno solo in fondo a
`lunedì`…`venerdì`), quindi i primi tre byte.

**D4 — Il giorno della settimana in una funzione comune.** Il calcolo ISO esce dal corpo di
`DayOfWeek` in una funzione `giornoSettimanaIso(const dateObj*)`, usata da `DayOfWeek` e da
`Format`, così le due non possono divergere.

## Risks / Trade-offs

- [Una parola maiuscola nel pattern viene interpretata (`Data` diventa `4ata`)] → regola di
  Moment.js, scritta nella spec con lo scenario; il testo si protegge con `[...]`.
- [`mar` vale sia marzo sia martedì] → convenzione italiana delle abbreviazioni a tre lettere.
