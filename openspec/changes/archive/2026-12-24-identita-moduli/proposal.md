# Proposta: un modulo e' il suo file, non il nome scritto nell'import

## Why

`import` cerca il file a partire dalla cartella del modulo che importa, ma la cache usa il nome cosi' come e' scritto. Lo stesso
nome in due cartelle indica due file, e lo stesso file puo' avere due nomi. Oggi (casi provati):

- `a/uno` e `b/due` fanno `import util`, ognuno con il suo `util` accanto: **`b/due` riceve quello di `a`**, senza errori;
- il programma importa `geo.base` e `geo/api` importa `base`, lo stesso file: **si esegue due volte**, con due copie delle
  variabili e due classi diverse con lo stesso nome;
- un'istanza salvata con `Save` da un modulo in `geo/` porta il nome `dati.punto`: un programma che importa `geo.dati` non la
  rilegge (`module not found for dati.punto`).

Serve anche prima dei moduli protetti (`module local`, change successiva): con la cache di oggi un gruppo potrebbe
ricevere il modulo interno di un altro.

## What Changes

- Ogni modulo ha un **nome completo**: il percorso dalla cartella del programma, con i punti. `geo/base.pcd` e' `geo.base`
  chiunque lo importi e comunque lo scriva. Gli `import` possono solo scendere nelle sottocartelle, quindi il nome completo
  c'e' sempre ed e' uno solo.
- La cache usa il nome completo: un file si esegue una volta sola, due file diversi sono due moduli.
- **BREAKING** Messaggi d'errore, `? modulo`, `? istanza`, `e.Module()` mostrano il nome completo: `geo.base:3: ...` dove prima poteva
  esserci `base:3: ...`.
- `Save` scrive il nome completo e `Retrieve` lo cerca dalla cartella del programma. I file gia' salvati con il nome corto si
  rileggono se fra i moduli caricati ce n'e' uno solo che finisce con quel nome.
- Un modulo nativo vince sempre, anche dentro un programma con il suo stesso nome (`time.cpl` che fa `import time`): oggi
  riceve se stesso.
- `verify`, che distingue gia' i moduli per percorso, usa gli stessi nomi completi.

Non cambia: la sintassi, dove si cerca il file, il simbolo creato dall'`import` (l'ultimo componente), i programmi con tutti i
moduli in una cartella sola.

Esempio, con `util.cpl` sia in `a/` sia in `b/`:

```
import a.uno        -- a/uno usa util di a
import b.due        -- b/due usa util di b      (oggi: util di a)
```

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `interpreter-modules`: nome completo, cache per nome completo.
- `native-modules`: la precedenza vale anche contro il programma principale.
- `value-serialization`: nome completo in `Save`, ricerca in `Retrieve`.
- `contract-verifier`: i nomi dei moduli letti.

## Impact

- **p-code gia' compilato**: il formato non cambia e non serve ricompilare, ma i `.pcd` di prima che si trovano nei casi qui sopra si
  comportano in modo diverso. E' un'eccezione alla regola di compatibilita', accettata da chi decide il progetto (2026-12-24).
- `interpreter.cpp`: `sys::loadModule`, `caricaModulo`, `Retrieve`, avvio e sessione interattiva. Nessun codice caldo.
- `verify.cpp`: `caricaModulo`. Compilatore, grammatica, `--jit` e librerie native: invariati.
- Test: `moduli_test.sh` e `test/moduli/` (nuovi: `runtest` non copia le sottocartelle).
- Documenti: `docs/moduli in cpl2.md`, `docs/cpl2 per LLM.md`, `AGENTS.md`.
