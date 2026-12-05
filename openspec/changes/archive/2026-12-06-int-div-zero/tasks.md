## 1. Codice

- [x] 1.1 `basetypes.cpp`: aiutanti per quoziente e resto interi (divisore 0 -> `domain_error("divisione intera per zero")`; `INT_MIN` e `-1` -> `INT_MIN` / `0`)
- [x] 1.2 `intObj::div` (dopo il ramo float), `intObj::idiv`, `intObj::mod` usano gli aiutanti

## 2. Verifica

- [x] 2.1 Fixture `test/int_div.cpl` + `.out`: divisioni normali (anche con segni negativi), `INT_MIN / -1`, `div`, `mod`, `1 / 0.0`
- [x] 2.2 Fixture di sola compilazione `test/int_div_err.cpl` con `/`, `div`, `mod` per zero e le attese nei commenti; verifica a mano riga per riga (stderr e codice 1)
- [x] 2.3 `make && ./runtest`: tutti i test passano
- [x] 2.4 `AGENTS.md`: la divisione intera per zero e' un errore runtime; `INT_MIN / -1` fa il giro
