## Why

Un `for each` visita sempre tutta la collezione: per fermarsi prima servono un `while` con l'indice o una variabile di controllo, perche' il
linguaggio non ha `break`, per scelta. Con i generatori infiniti (`parllelism.cpl` 11) la chiusura dovra' darla chi consuma. La si scrive nella testa,
accanto al filtro `with`: il ciclo ha ancora tutte le sue uscite dichiarate li'.

## What Changes

- `for each int v in a while v < 100`: la condizione si valuta su ogni elemento appena preso, prima del corpo; se e' falsa il ciclo finisce.
- `for each int v in a until somma > 1000`: la condizione si valuta dopo il corpo; se e' vera il ciclo finisce senza prendere un altro elemento.
- `while`, `with` e `until` si combinano, in qualunque ordine, ciascuna una volta. Valgono anche nelle comprensioni di array e dict.
- `verify`, `native auto` ed `elaborate` li trattano come gli altri salti.
- Correzione di `verify`: con un filtro `with` che chiama una funzione, un invariante di ciclo poteva essere `proved` e fallire a runtime.

## Capabilities

### Modified Capabilities
- `foreach-statement`: le clausole `while` e `until`
- `array-comprehension`, `dict-comprehension`: le stesse clausole
- `loop-invariants`: l'invariante all'uscita con `until`
- `contract-verifier`: gli invarianti quando il filtro salta un elemento

## Impact

`cpl2.gram` (e i file generati), `parser.c`, `verify.cpp`, prove e manuali. Nessun pcode nuovo, nessun cambio di versione, interprete invariato. I
sorgenti di oggi danno lo stesso p-code: `while` e `until` in quel punto erano errori di sintassi.
