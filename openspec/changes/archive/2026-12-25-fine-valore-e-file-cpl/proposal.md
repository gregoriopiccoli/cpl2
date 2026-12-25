# Proposta: `*--*` alla fine di un valore, `*----*` alla fine di un gruppo, lettura dei file del vecchio cpl

## Why

Tre punti sul formato di `Save`/`Retrieve`:

- **Nessun controllo di fine valore.** Un file troncato o una riga in piu' si scoprono solo per caso. Il vecchio cpl chiude ogni valore con `*--*`.
- **Un gruppo di valori non puo' crescere.** Se un programma nuovo legge un valore in piu' da un file scritto prima, prende la riga di qualcos'altro o
  trova la fine del file. Il vecchio cpl ha un terminatore: arrivati li', le letture danno il valore di default e non avanzano.
- **I file del vecchio cpl non si rileggono**: `Im.C`, `Nil`, `'testo` sono righe sconosciute.

## What Changes

- **`Save` scrive `*--*`** dopo ogni valore e **`Retrieve` lo pretende**: se manca e' un errore.
- **`f.SaveTerm()`** scrive `*----*`, la fine di un gruppo; **`f.RetrieveTerm()`** la legge. Nomi e riga sono quelli del vecchio cpl.
- **`f.Retrieve(any fallback)`**: sulla riga `*----*` restituisce `fallback` (`nil` se manca) e **non avanza**, finche' non si chiama `RetrieveTerm`.
- **`Retrieve` riconosce da solo un valore del vecchio cpl** dal carattere U+FFFC che lo precede, e lo legge. `Save` scrive solo il formato di cpl2.

## Impact

- `interpreter.cpp` (`salvaValore`, `lettore`, `fileObj`, i metodi di `File`), `verify.cpp` (firme), `nativi/file.cpl`, test, manuali. Niente nel
  compilatore, nessun pcode, nessuna versione nuova.
- **I file gia' scritti da cpl2 non hanno `*--*`** e non si rileggono piu' senza aggiungerlo, anche da un `.pcd` gia' compilato: `Save` esiste dal
  2026-12-20 (vedi D2 del design per l'alternativa).
- I file scritti dal vecchio cpl con l'opzione `ansi` restano fuori (deciso dal proprietario).
