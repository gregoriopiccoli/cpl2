## Why

`native auto` traduce solo func su `int`, `float`, `bool` e `str`. Restano fuori proprio i calcoli che ci mettono di
piu': ordinare, cercare, un crivello, le matrici, contare le parole. Con un prototipo un ordinamento di 200000
elementi passa da 456 a 19 ms.

## What Changes

- **Array e dizionari nei corpi `native auto`**: variabili locali, parametri e risultato, anche annidati
  (`array[array[float]]`, `dict[array[str]]`). Gli elementi sono `int`, `float`, `bool`, `str`, con o senza `!`.
- **Un array ricevuto si modifica sul posto**, come in cpl2: chi chiama vede le modifiche, anche dopo un errore.
  Non viene copiato tutto: si copiano solo i pezzi toccati.
- **Costrutti nuovi**: letterali, `array[int](...)`, `a[i]`, `m[i, j]`, `d[k]`, `for each`, comprensioni,
  `all`/`exists` su una collezione, `Len` e i metodi di array e dict, tranne `Values`.
- **Stesso comportamento di cpl2 con `-c`**: indici, chiavi, `nil`, contenitori costanti, ordine di visita dei dizionari.
- **Interfaccia delle librerie, versione 3**, dichiarata solo se un contenitore passa il confine. Le librerie delle
  versioni 1 e 2 continuano a funzionare.

Le func `native` scritte a mano non cambiano: accettano ancora solo i quattro tipi semplici.

Esempi in `esempi/`: `contenitori.cpl`, `uso.cpl` con la sua uscita, `errori.cpl`, `prototipo.h`.

## Capabilities

### New Capabilities

Nessuna.

### Modified Capabilities

- `native-translation`: che cosa si traduce; contenitori ricevuti, restituiti e condivisi; ordine dei dizionari.
- `native-libraries`: i tipi al confine di `native auto`; la versione 3 dell'interfaccia.

## Impact

- `traduci.c`: tipi con struttura al posto di una lettera; una quindicina di pcode in piu'.
- `cpl2_contenitori.h` (nuovo): array e dizionari; `cpl2_native.h`: versione 3.
- `parser.c`: i tipi ammessi nella firma di `native auto`.
- `interpreter.cpp`: le funzioni con cui la libreria legge e scrive i contenitori. Nessun cambiamento ad `arrayObj` e
  `dictObj`.
- Nessun pcode nuovo, nessun cambio di `PCODE_VERSIONE`, grammatica e `verify` invariati.
- `native_test.sh`, `traduci_casuali.py`, guida `docs/librerie native in cpl2.md`, `AGENTS.md`.
