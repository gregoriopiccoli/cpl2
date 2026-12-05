# Tasks

## 1. Rinomino nell'interprete

- [x] 1.1 In `interpreter.cpp` sostituire `"occorrenza"` con `"occurrence"` in `BUILTIN_ARGS(At,...)` e `BUILTIN_ARGS(RAt,...)` e nelle due chiamate a `args.interoOpzionale(2,...)`; verificare con `grep -n '"occorrenza"' interpreter.cpp` che non restino occorrenze
- [x] 1.2 In `cercaOccorrenza` cambiare il messaggio in `chi+": occurrence deve essere >= 1"`; verificare con `make` che compili
- [x] 1.3 Controllare che ogni altro `BUILTIN_ARGS` dichiari solo nomi inglesi (oggi `typecheck` con `on`); verificare con `grep -n 'BUILTIN_ARGS' interpreter.cpp`

## 2. Test e documentazione

- [x] 2.1 In `test/at.cpl` cambiare la chiamata mista in `At("a", source:="casa", occurrence:=2)` e aggiungere `? RAt("a", "casa", occurrence:=2)` con la riga `1` corrispondente in `test/at.out` e nell'attesa del commento iniziale; verificare con `make && ./runtest` (exit 0)
- [x] 2.2 In `test/at_err.cpl` aggiornare le attese nei commenti (`'occurrence' non e' un int`, `occurrence deve essere >= 1`) e aggiungere la riga `? At("a", "casa", occorrenza:=2)  // parameter 'occorrenza' not found calling At`; verificare a mano ogni riga nuova o cambiata con `./compiler` e `./interpreter` su un file di una sola chiamata, confrontando stderr con il commento
- [x] 2.3 In `AGENTS.md` sostituire `At(find,source,occorrenza:=1)` con `At(find,source,occurrence:=1)` e dire che i parametri dei built-in hanno nomi inglesi; verificare con `grep -n occorrenza AGENTS.md` che restino solo usi in prosa

## Workflow follow-up

- Archiviare la change dopo la revisione, così che `openspec/specs/builtin-functions/spec.md` prenda il requisito nuovo e i nomi aggiornati.
