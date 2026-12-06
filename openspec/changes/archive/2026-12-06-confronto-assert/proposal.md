## Why

Il confronto concatenato (`0<=idx<dim`) e `assert` compilano ma non girano: il compilatore emette
`LT_LT`, `LE_LE`, `LT_LE`, `LE_LT` e `ASSERT`, e l'interprete si ferma con
`pcode not implemented: LE_LT (pcode 15)`. Sono i due pezzi che mancano per far girare `Slice` e
`Storeslice` di `deptypes.cpl`, e non dipendono dai generici.

## What Changes

- Il confronto concatenato a tre termini gira: `a<b<c`, `a<=b<=c`, `a<b<=c`, `a<=b<c` valgono
  `true` quando valgono entrambi i confronti, con le regole dei confronti singoli `<` e `<=`
  (int, float e misti, date e orari, stringhe se oggi le confronta `<`; gli stessi errori per i
  tipi che non si confrontano). Il termine centrale si valuta una volta sola.
- `assert <condizione>` e `assert <condizione> : <messaggio>` girano: con la condizione `true`
  non fanno niente, con `false` interrompono il programma con un errore a runtime
  (`assert fallito`, oppure `assert: <messaggio>`), riportato come gli altri:
  `<modulo>:<riga>: <messaggio>`, codice d'uscita 1. Una condizione che non e' un bool e' un errore.
- `assert` e' sempre attivo, con e senza `--typecheck`.

Fuori da questa change: catene di quattro o piu' termini (`a<b<c<d`, oggi un errore di
sintassi) e catene con `>`/`>=`; `pre`, `post`, `require`, `ensure`, `assume`, `invariant`
(restano non implementati); un'opzione per spegnere gli `assert`; la correzione di
`deptypes.cpl`, che scrive `assert(cond, "msg")` invece di `assert cond : "msg"`.

## Capabilities

### New Capabilities

- `chained-comparison`: il confronto concatenato a tre termini: valore, ordine di valutazione,
  tipi ammessi ed errori.
- `assert-statement`: l'istruzione `assert`: quando interrompe il programma, il messaggio,
  la condizione non bool.

### Modified Capabilities

(nessuna)

## Impact

- `interpreter.cpp`: quattro pcode di confronto concatenato e `ASSERT` (classi `pcode...` e
  `case` in `makePCode()`).
- Nessun cambio di compilatore, grammatica o formato del p-code: i pcode esistono gia' e il
  compilatore li emette gia'.
- Nuovi fixture in `test/`; `AGENTS.md` (l'elenco dei costrutti che non girano e la descrizione
  dei due costrutti).
