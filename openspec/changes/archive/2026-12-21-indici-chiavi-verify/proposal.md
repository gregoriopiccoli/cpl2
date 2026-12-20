# Proposta: verify controlla indici e chiavi

## Why

`a[i]`, `a[i] := v`, `t[i]` e `d[k]` sono oggi opachi per `verify` (`SLICE`/`STORESLICE` contano come
una chiamata: valore qualunque, variabili di modulo arbitrarie), mentre l'interprete si ferma con:

- `array: index 5 out of range` / `tuple: index 2 out of range` (anche negativo, anche in scrittura);
- `slicing an array with a non integer index` (`a["x"]`, `a[nil]`, `a[1.0]`, `a[true]`);
- `b: key not found in dict` (lettura di una chiave assente; la scrittura la crea);
- `slice not implemented` / `storeslice not implemented` (indicizzare una stringa, un intero, `nil`).

Sono le voci 3.1 e 3.2 di `verify.cpl`, quinte nella priorita' del file. Oggi `verify` sa della
lunghezza di un array solo che `a.Len` e' un intero `>= 0`, ogni volta nuovo: un `? a[i]` dentro `if i < a.Len` non si
puo' dimostrare.

## What Changes

- **Lunghezza**: un array, una tupla o un dict ha una lunghezza simbolica `lun(id, stato)` (una
  funzione non interpretata dell'identita' del valore, `Val::id`, e della versione dello stato degli
  oggetti, gia' usata dalle leggi): `a.Len` la restituisce, quindi due letture di `a.Len` senza
  effetti in mezzo sono lo stesso numero. Un letterale appena costruito ha la lunghezza dei suoi
  elementi, una tupla di tipo `tuple[...]` il numero di posizioni.
- **`index`**: un obbligo a ogni `a[i]` e `a[i] := v` su un valore di genere `#array` o `#tuple`:
  `i` e' un intero e `0 <= i < lun(a)`. Un indice che non e' un intero (tag noto, o un genere noto:
  stringa, float) o negativo e' un errore certo; il limite superiore si decide con la lunghezza
  simbolica (`proved` dentro `if i < a.Len`, `refuted` su un letterale corto, `not proved` altrimenti).
- **`key`**: un obbligo a ogni lettura `d[k]` su un valore di genere `#dict`: la chiave c'e'. Si
  dimostra con `d.Has(k)` vero sullo stesso `d` (stesso `id` e stato) e la stessa chiave, dopo una
  scrittura `d[k] := v` senza effetti in mezzo, o su un dict scritto nel codice con chiavi costanti;
  `refuted` solo su un dict letterale senza quella chiave; altrimenti `not proved`.
- **Ricevente non indicizzabile**: `x[i]` su un valore di genere noto che non e' un array, una
  tupla, un dict o un'istanza (stringa, int, bool, data, `nil`...) e' l'obbligo `index` certo.
- Su un array, una tupla o un dict `SLICE`/`STORESLICE` non eseguono codice: niente effetti di
  chiamata (oggi tutte le variabili di modulo diventano arbitrarie). Una scrittura `a[i] := v`
  cambia la versione dello stato (gli elementi cambiano) ma non la lunghezza di `a`.
- `Append`/`Insert` (+1), `Remove` (-1) e `Clear` (0) di un array legano la lunghezza dopo a quella
  prima, cosi' `b := []`, `b.Append(7)`, `? b[0]` e' dimostrato.
- Le righe `not proved` nuove (`a[i]` con `i` qualunque, `d[k]` su un dict qualunque) restano
  visibili senza `--all`, come per gli argomenti dei built-in (decisione del proprietario,
  2026-12-20, dopo il confronto: 71 righe in 18 sorgenti).
- Fuori: il valore degli elementi (resta qualunque), gli indici multipli (`MULTISLICE`), le istanze
  con `Slice`, i contenitori resi costanti da `const` (voce 3.7), la lunghezza dopo `Remove`/`Clear`
  di un dict, `Clone()`.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `contract-verifier`: la lunghezza simbolica, gli obblighi `index` e `key`.

## Impact

- `verify.cpp`: `SLICE`/`STORESLICE` modellati per i generi contenitore; `LOADX Len` e la chiamata a
  `Has` legati a `lun`/`ha`; `condizioniBI` di `Insert`/`Remove` usano `lun` invece di `lunRic`.
- Test: `test/verifica/indici_chiavi.cpl` + `.ver`, le confutazioni in `controesempi.cpl`; molti
  `.ver` con contenitori guadagnano righe `index`/`key` (le `not proved` visibili anche senza
  `--all`): si controllano una per una.
- Interprete, compilatore e p-code invariati.
- Manuale `docs/verify in cpl2.md`; `verify.cpl` (3.1, 3.2); `AGENTS.md`.
