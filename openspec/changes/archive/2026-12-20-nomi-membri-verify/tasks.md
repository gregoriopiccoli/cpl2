# Tasks

## 1. Tabella e unita'

- [x] 1.1 `Unita::classe`; `MembroClasse::locale`/`costante` da `LOCAL`/`CONST` e per regola (metodi, template, enum, stati); verifica: `VERIFY_UNITA=1` sulle fixture con classi

## 2. Nomi nei metodi

- [x] 2.1 `maiDichiarato` nei metodi con la tabella della classe; `not proved` se una derivata del modulo lo dichiara; verifica: nome mai dichiarato, membro proprio, ereditato, parametro di tipo, campo di una derivata, classe incerta, funzioni nascoste

## 3. Membri con il punto

- [x] 3.1 `LOADX`/`STOREX`: l'obbligo `member x of C` (assente, accessore, local, costante), esatto o no; `C.x` sulla classe; verifica: i casi di `proposal.md` contro l'interprete

## 4. Test e documentazione

- [x] 4.1 `test/verifica/nomi_membri.cpl` + `.ver`, le confutazioni in `controesempi.cpl`; verifica: `./verify_test.sh`
- [x] 4.2 Confronto vecchio/nuovo `verify` su tutti i sorgenti, ogni `refuted` nuovo controllato con l'interprete; `.ver` rigenerati; verifica: `./verify_test.sh`
- [x] 4.3 `docs/verify in cpl2.md`, `verify.cpl` (6.1-6.4), `AGENTS.md`, `todo.md`; verifica: gli esempi danno l'output scritto
- [x] 4.4 `make && ./runtest && ./verify_test.sh && ./repl_test.sh`; verifica: tutti passati
