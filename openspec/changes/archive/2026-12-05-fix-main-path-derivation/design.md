# Design

## Context

Vedi `proposal.md`. Oggi:

```
main ── pcodePathFor(arg) ──► runModule(fn)
                                 currentDir = dirOfPath(fn)
                                 modname = extractModName(fn)   // basename meno 4 caratteri
                                 sys::execModule(modname) ──► loadModule(modname)
                                                                ├─ cache per nome
                                                                ├─ modulo nativo per nome
                                                                └─ modulePathFor(modname,currentDir) = dir/modname.pcd
```

Il percorso calcolato da `pcodePathFor` si perde: si ricostruisce dal nome. `benchPcd` chiama lo
stesso `runModule` a ogni iterazione. `runPcd` esiste ancora ma `main` non lo usa più.

## Goals / Non-Goals

**Goals:**
- Il programma principale si carica esattamente dal percorso derivato.
- Gli `import` restano invariati: nome -> cache -> nativo -> `dir/nome.pcd`.

**Non-Goals:**
- Il comportamento di `-b` su un file che non si carica e il suo codice d'uscita.
- Togliere `runPcd` (lo citano `AGENTS.md` e il ramo `--test`; resta).

## Decisions

### D1. Separare "carica da un percorso" da "risolvi un nome"

`sys::loadModule(name)` si divide in due:
- `loadModule(name)` per gli `import`: cache per nome, modulo nativo, poi
  `caricaModulo(name, modulePathFor(name, currentDir))`;
- `caricaModulo(name, path)`: il corpo di oggi dopo la derivazione (carica il `.pcd`, crea il
  `moduleObj`, lo mette in cache sotto `name`, lo esegue con `currentDir` = directory di `path`).

`runModule(fn)` chiama `caricaModulo(nomeModulo(fn), fn)` direttamente: niente ricerca per nome,
quindi niente modulo nativo e niente `.pcd` riaggiunto. `execModule` resta per gli usi per nome.

Alternativa scartata: far restituire a `extractModName` il nome corretto e lasciare il giro per
nome. Correggerebbe `x.pc`, ma non `x.cpl`/`y.txt` (il percorso si ricostruirebbe comunque con
`.pcd`) né `time.pcd`.

### D2. Il nome del programma principale

`nomeModulo(fn)` = nome di base (dopo l'ultima `/`) senza la parte dall'ultimo punto; senza
punto, il nome di base intero. Sostituisce `extractModName`. È il nome dei messaggi d'errore, di
`thismodule` e la chiave della cache: un modulo che importa il nome del programma principale
continua a ricevere il programma principale, com'è oggi.

## Risks / Trade-offs

- [Chi usava `./interpreter x.cpl` per eseguire `x.pcd` riceve un errore] → è il comportamento
  scritto nella spec; con la change `--jit` tornerà disponibile, in modo esplicito.
- [Un programma principale chiamato come un modulo nativo (`time.pcd`) entra in cache come
  `time`: un suo `import time` riceve il programma stesso, non il modulo nativo] → caso limite,
  coerente con la cache per nome di oggi; documentato in `AGENTS.md`.
