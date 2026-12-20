# Tasks

## 1. Lunghezza

- [x] 1.1 `lun(id, stato)` non interpretata, assiomi, letterali e tuple di tipo; `LOADX Len` sui contenitori; `condizioniBI` di `Insert`/`Remove` con `lun`; verifica: `a.Len = a.Len`, letterale, dopo un `Append`

## 2. index

- [x] 2.1 `SLICE`/`STORESLICE` su `#array`/`#tuple`: l'obbligo `index`, nessun effetto, la scrittura cambia lo stato ma non la lunghezza; ricevente non indicizzabile; verifica: i casi di `proposal.md` contro l'interprete

## 3. key

- [x] 3.1 la chiave come termine, `ha(id, stato, chiave)`, `Has`, la scrittura, i letterali con chiavi costanti; `SLICE` su `#dict`: l'obbligo `key`; verifica: i casi di `proposal.md` contro l'interprete

## 4. Test e documentazione

- [x] 4.1 `test/verifica/indici_chiavi.cpl` + `.ver`, le confutazioni in `controesempi.cpl`; verifica: `./verify_test.sh`
- [x] 4.2 Confronto vecchio/nuovo `verify` su tutti i sorgenti, ogni `refuted` nuovo controllato con l'interprete; contare le righe `not proved` nuove e, se sono molte, chiedere al proprietario se elencarle; `.ver` rigenerati; verifica: `./verify_test.sh`
- [x] 4.3 `docs/verify in cpl2.md`, `verify.cpl` (3.1, 3.2), `AGENTS.md`, `todo.md`; verifica: gli esempi danno l'output scritto
- [x] 4.4 `make && ./runtest && ./verify_test.sh && ./repl_test.sh`; verifica: tutti passati
