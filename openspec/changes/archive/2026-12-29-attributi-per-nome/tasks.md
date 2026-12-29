# Tasks

## 1. Compilatore e interprete
- [x] 1.1 Errore di compilazione per `LoadAttr`/`StoreAttr` (e `get_`/`set_`) come membri di una classe (D3)
- [x] 1.2 `LoadAttr`, `StoreAttr` e `AttrType` in `NATIVE_METHODS(instance)`, trovati da `instanceObj::load` (D2, D4, D5, D8)
- [x] 1.3 Il tipo sempre controllato, anche con accessori e deleghe (D6)
- [x] 1.4 Callgrind; prova con il GC a ogni allocazione (D7, D13)

## 2. verify
- [x] 2.1 Nome costante: come `o.x` e `o.x := v` (D10)
- [x] 2.2 Nome qualunque: obblighi, effetti, `reads`/`modifies` (D11)
- [x] 2.3 Programmi casuali contro l'interprete, in `verify_test.sh` (D13)

## 3. Test
- [x] 3.1 `test/attributi_per_nome.cpl`: attributi, metodi, accessori, stati, deleghe, eventi, invarianti, ereditarieta', errori, tipi con e senza `-c`
- [x] 3.2 `test/attributi_per_nome_err.cpl` (compilazione); `test/verifica/attributi_per_nome.cpl` e i casi confutati in `controesempi.cpl`
- [x] 3.3 `ipc_test.sh`, `native_test.sh`, `nativi_test.sh`, `check_test.sh` (tipo controllato senza opzioni)
- [x] 3.4 Tutte le suite; `.pcd` delle fixture identici

## 4. Documenti
- [x] 4.1 `nativi/builtin.cpl`, manuali `classi`, `verify`, `cpl2 per LLM`, `AGENTS.md`
