## 1. Interprete

- [x] 1.1 `nilObj`: `plus minus mult div idiv mod lt le ge gt uminus` con `erroreNilSinistra`
- [x] 1.2 `erroreOperando(msg, o)` in `basetypes.cpp`, chiamata dai rami d'errore di `check_int`,
  `to_float`, `check_num`, `check_str` e dei `confronta` di date, datetime, clocktime
- [x] 1.3 messaggi `integer div with a non integer` e `integer mod with a non integer`
- [x] 1.4 callgrind su `fib(22)`: nessun aumento

## 2. Fixture

- [x] 2.1 `test/uguaglianza.cpl` + `.out`: dieci casi di nil a sinistra, a destra, unario, catena
- [x] 2.2 `test/with_types.out` e `test/verifica/controesempi.out` con i messaggi nuovi
- [x] 2.3 `./runtest` verde; `controesempi.cpl` dà l'output atteso

## 3. Documentazione

- [x] 3.1 `AGENTS.md`: paragrafo di `=` e `<>` con nil
