# Tasks

## 1. Interprete

- [x] 1.1 `interpreter.cpp`: `tabellaMetodi::accessori`, riempita in `cercaMetodo` (metodi `get_<X>` senza parametri), e `cercaAccessore(t, nome)`
- [x] 1.2 `eseguiAccessore(ricevente, f)` `noinline`, sulla pila di `interpCorrente` come `instanceObj::slice`
- [x] 1.3 `load` di `strObj`/`arrayObj`/`dictObj`/`tupleObj`: metodo, poi accessore, poi l'errore di oggi; `store`: `<tipo>: X e' in sola lettura` per un accessore
- [x] 1.4 Rinominare le quattro `BUILTIN_FUNC(int, Len, ())` in `get_Len` (`END_BUILTIN(get_Len)`); i messaggi del corpo restano `Len: ...`
- [x] 1.5 callgrind: un ciclo con `a.Len` non costa piu' di prima con `a.Len()`; `fib(22)` invariato

## 2. Test

- [x] 2.1 Sostituire `.Len()` con `.Len` in `array_methods`, `contratti`, `dict_methods`, `index_bounds`, `variadici`, `referenza`, `referenza_err`, `str_methods`, `str_methods_err`, `tuple_methods`, `typed_ctor` (e commenti)
- [x] 2.2 Righe che stampavano il metodo legato (`? d.Len`, `? e.Len`) e i casi `x.Len := 1`: aggiornare `.out` (ora l'int, `<tipo>: Len e' in sola lettura`)
- [x] 2.3 Nuovi casi: `? "pippo".get_Len()`, `? "pippo".get_Len` (firma), e in un `try` `a.Len()` (`call (with interpreter) not implemented`) e `s.Len := 1`
- [x] 2.4 `make && ./runtest` tutto verde; `grep -rn "\.Len()" test/*.cpl` vuoto

## 3. Documentazione

- [x] 3.1 `AGENTS.md`: metodi di str/array/dict/tuple (`Len` accessore, `get_Len`, regola dei built-in `get_X`), costruttore tipizzato (`(array[int](4,5)).Len`)
- [x] 3.2 `## Purpose` di `openspec/specs/{string,array,dict,tuple}-methods/spec.md`: `Len` come accessore
- [x] 3.3 `todo.md`: le altre proprieta' dei built-in (`Year`, `Month`, `Day`, `Hour`, ..., `Message`, `Line`) come accessori `get_X`; messaggio piu' chiaro per la chiamata di un valore non chiamabile
