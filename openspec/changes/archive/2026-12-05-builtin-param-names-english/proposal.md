# Proposal

## Why

`At` e `RAt` hanno due parametri con nome inglese (`find`, `source`) e il terzo in italiano
(`occorrenza`). Con i parametri per nome il nome fa parte dell'interfaccia del built-in
(`At("a", source:="casa", occorrenza:=2)`), quindi la mescolanza si vede nel sorgente cpl2.
Si vuole una regola unica: **tutti** i parametri dei built-in hanno nomi inglesi.

## What Changes

- **BREAKING** Il terzo parametro di `At` e `RAt` si chiama `occurrence` invece di `occorrenza`:
  `At("a", "casa", occurrence:=2)`. Il nome vecchio diventa un parametro sconosciuto
  (`parameter 'occorrenza' not found calling At`). Le chiamate posizionali non cambiano.
- I messaggi d'errore che nominano il parametro usano il nome nuovo:
  `At: il parametro 'occurrence' non e' un int`, `At: occurrence deve essere >= 1`. Il resto del
  messaggio resta in italiano come oggi (`find non puo' essere vuota` nomina gia' un parametro
  inglese dentro una frase italiana).
- Nuova regola per i built-in: ogni nome di parametro dichiarato e' una parola inglese. Oggi
  `typecheck(on)` la rispetta gia', quindi l'unico rinomino e' `occorrenza`.
- Fuori perimetro: i nomi dei built-in stessi, la lingua dei messaggi d'errore, i parametri
  di proc/func scritti in cpl2 (sono dell'utente).

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `builtin-functions`: nuovo requisito "nomi dei parametri in inglese"; i requisiti su
  parametri per nome, controllo dei tipi, `At`, `RAt` e validazione di `find`/`occorrenza`
  cambiano il nome del terzo parametro e i messaggi che lo citano.

## Impact

- `interpreter.cpp`: le dichiarazioni `BUILTIN_ARGS(At,...)` e `BUILTIN_ARGS(RAt,...)`, il nome
  passato a `interoOpzionale` e il messaggio in `cercaOccorrenza`. Nessun p-code nuovo, nessun
  cambiamento a compilatore, grammatica o formato `.pcd`.
- `test/at.cpl` (chiamata per nome mista) e `test/at_err.cpl` (attese nei commenti); `test/at.out`
  non cambia.
- `AGENTS.md`: la riga sui built-in `At(find,source,occorrenza:=1)`.
- Programmi cpl2 esistenti che passano `occorrenza:=` per nome: vanno corretti a mano.
