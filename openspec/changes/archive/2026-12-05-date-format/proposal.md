# Proposal

## Why

Una data si stampa solo in ISO (`2026-10-04`): per mostrarla come si scrive in italiano
(`04/10/2026`, `domenica 4 ottobre 2026`) bisogna scomporla con `Day()`, `Month()`, `Year()` e
ricomporla a mano con gli zeri. Un metodo `Format(pattern)` lo fa in una chiamata, ed era
l'unico pezzo rimasto fuori dalla change dei metodi di `date`.

## What Changes

- **Metodo `Format(str pattern:="YYYY-MM-DD")` di `date`**: restituisce la data scritta secondo il
  pattern, con token di lettere (stile Moment.js): `YYYY`, `YY`, `MM`, `M`, `DD`, `D`, `MMMM`,
  `MMM` (nome del mese), `dddd`, `ddd` (nome del giorno), testo letterale fra `[` e `]`. Ogni
  altro carattere passa così com'è. Senza argomento (o con `nil`) il risultato è l'ISO, come la
  stampa.
- **Nomi in italiano, minuscoli**, scritti nel codice (nessun locale del sistema): `ottobre`/`ott`,
  `domenica`/`dom`; le abbreviazioni sono le prime tre lettere.
- I token di data sono maiuscoli e quelli dei nomi del giorno minuscoli, lasciando `HH`, `mm`,
  `ss` liberi per ore, minuti e secondi quando esisteranno `datetime`/`clocktime`.
- Una `[` senza `]` è un errore a runtime.
- Fuori ambito: `ParseDate` (la lettura con lo stesso pattern), altri token (`E`, `DDD`, `Q`,
  `W`), altre lingue.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `date-methods`: aggiunge il requisito del metodo `Format`.

## Impact

- `interpreter.cpp`: il metodo `Format` in `NATIVE_METHODS(date)` e le tabelle dei nomi.
- `test/`: fixture `date_format` e casi d'errore in `date_methods_err`.
- `AGENTS.md`.
