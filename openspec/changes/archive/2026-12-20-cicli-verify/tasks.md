# Tasks

## 1. for

- [x] 1.1 `FOR_TO`/`FOR_DOWNTO`: l'obbligo `for <i>` (tre interi, segno del passo) al posto delle ipotesi; `FOR_NEXT`: l'obbligo sulla variabile; verifica: passo nullo, negativo, letterale 0, protetto da un `pre`, variabile resa nil, quantificatore

## 2. for each

- [x] 2.1 `FOREACH_INIT`: l'obbligo `for each` per ogni collezione (genere iterabile), il genere ricordato per l'iteratore; verifica: intero, nil, stringa, istanza, array, dict, tupla, enum, `any`
- [x] 2.2 `FOREACH_KEY`: niente tuple ne' enum; il parallelo: lunghezze dei letterali; verifica: casi nel test, anche nelle comprensioni

## 3. Test e documentazione

- [x] 3.1 `test/verifica/cicli.cpl` + `.ver`, le confutazioni con ingressi in `controesempi.cpl` (il messaggio dell'interprete); verifica: `./verify_test.sh`
- [x] 3.2 Confronto vecchio/nuovo `verify` su tutti i sorgenti; rigenerare i `.ver` cambiati dopo il controllo; verifica: `./verify_test.sh`
- [x] 3.3 `docs/verify in cpl2.md`, `verify.cpl` (4.1-4.4), `AGENTS.md`, `todo.md`; verifica: gli esempi danno l'output scritto
- [x] 3.4 `make && ./runtest && ./verify_test.sh && ./repl_test.sh`; verifica: tutti passati
