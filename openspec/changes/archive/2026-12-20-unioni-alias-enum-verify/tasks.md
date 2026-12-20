# Tasks

## 1. Unioni

- [x] 1.1 `OR_TYPE` in `passo` e in `valutaTipi`: il `TipoS` di genere `|` (alternative appiattite; `T_UNK` se un'alternativa lo e', `T_ANY` se una e' `any`), lo slot con `t = T_ANY`; `NOT_TYPE` su un'unione; verifica: casi nel test
- [x] 1.2 `entra` e `sottotipoCerto` per le unioni; la promozione in `adatta`/`scrivi`/`dichiara`; nessun `effetti()` per una scrittura in un'unione modellata; verifica: `int|float`, `float|str`, `int!|str`, `(int|str)!`

## 2. Alias ed enum

- [x] 2.1 `aliasModulo` (intervallo dei pcode di ogni `TYPEDECL` del modulo) e la risoluzione in `valutaTipi` (memorizzata, guardia contro la ricorsione) e in `passo` (`LOAD_MODULE`, `LOAD_LOCAL` nel modulo, `LOAD` non dichiarato fuori dai metodi); verifica: alias di array, di unioni, di classi, di alias, come parametri
- [x] 2.2 `enumModulo` (da `ENUM` del modulo), il genere `#e:<nome>`, `LOADX` di un valore su un enum senza effetti; verifica: casi nel test

## 3. is e switch type

- [x] 3.1 `appartiene` con il tipo completo: generi, enum, unioni, alias con le regole di `is`, senza effetti; verifica: casi nel test (anche `switch type`)

## 4. Test e documentazione

- [x] 4.1 `test/verifica/unioni_alias_enum.cpl` + `.ver`, le confutazioni con ingressi in `controesempi.cpl`; ogni caso confrontato con `./interpreter -c`; verifica: `./verify_test.sh`
- [x] 4.2 Confronto vecchio/nuovo `verify` su tutti i sorgenti; rigenerare i `.ver` cambiati dopo il controllo di ogni riga; verifica: `./verify_test.sh`
- [x] 4.3 `docs/verify in cpl2.md`, `verify.cpl` (2.1, 2.3, 2.4), `AGENTS.md`, `todo.md`; verifica: gli esempi danno l'output scritto
- [x] 4.4 `make && ./runtest && ./verify_test.sh && ./repl_test.sh`; verifica: tutti passati
