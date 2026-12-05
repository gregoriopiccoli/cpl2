## 1. Codice

- [x] 1.1 `notType::print` in `interpreter.cpp`: `stampaTipo(ty)+"!"`, e `stampaTipo(base)+"! with(...)"` quando `ty` e' un `withType`
- [x] 1.2 `make` e verifica a mano: `type int not a`, `array[str not]`, `tuple[int!,str]`, `any not`, `int not with true`, firma di `proc p(int not x)`, messaggio di `var int not i := nil` con `-c`

## 2. Fixture

- [x] 2.1 Rigenerare i 9 `.out` toccati (at, str_methods, array_methods, dict_methods, date_methods, time_mod, type_print, with_types, typecheck_builtin) e controllare che il diff contenga solo `not X` -> `X!`
- [x] 2.2 Aggiornare i messaggi attesi nei commenti dei `_err.cpl` e le intestazioni delle fixture che riportano l'output
- [x] 2.3 Aggiungere a `test/type_print.cpl` i casi `array[str not]`, `tuple[int!,str]` e la firma con parametro not
- [x] 2.4 Verificare le righe d'errore dei `_err.cpl` una per una (stesso script dei cambiamenti precedenti)
- [x] 2.5 `make && ./runtest`: tutti i test passano

## 3. Documentazione

- [x] 3.1 `AGENTS.md`: ogni stampa `not X` diventa `X!`; nota che nel sorgente `X not` e `X!` sono sinonimi
