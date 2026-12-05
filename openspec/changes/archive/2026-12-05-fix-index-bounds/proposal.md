# Proposal

## Why

`a[i]` e `a[i] := x` su array e tuple non controllano l'indice: `arrayObj`/`tupleObj` usano
`vector::operator[]` direttamente. Un indice fuori dai limiti legge memoria a caso (`a[5]` su
`[1,2]` termina con un segmentation fault, `t[5]` su `|1,2|` stampa un valore qualunque) o la
corrompe (`a[-1] := 3` termina con `double free or corruption`, exit 134). Un errore del
programma deve diventare un errore a runtime con la sua riga, non un crash.

## What Changes

- Lettura e scrittura per indice di **array** e **tuple** controllano l'indice: valido da `0` a
  numero di elementi meno uno; fuori (anche negativo, anche su un array vuoto) l'esecuzione
  fallisce con `array: index <i> fuori dai limiti` o `tuple: index <i> fuori dai limiti`,
  riportato come ogni errore a runtime (`<modulo>:<riga>: ...`, exit 1).
- La scrittura oltre la fine non allunga l'array: per aggiungere c'è `Append`.
- Nessun cambiamento per gli indici validi, per i dizionari (chiavi) e per gli errori di tipo
  dell'indice già esistenti.

## Capabilities

### New Capabilities

- `indexed-access`: lettura e scrittura per indice di array e tuple, con i limiti e gli errori.

### Modified Capabilities

(nessuna)

## Impact

- `interpreter.cpp`: `arrayObj::slice`/`storeslice`, `tupleObj::slice`/`storeslice`.
- `test/`: nuova fixture `index_bounds` (casi validi) e `index_bounds_err` (errori, a mano).
- `AGENTS.md`: la nota "a[i] has no bounds check" diventa la regola nuova.
