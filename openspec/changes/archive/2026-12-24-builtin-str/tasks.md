# Tasks

## 1. Interprete

- [x] 1.1 `BUILTIN_FUNC(str, Str, (P_ANY(value)))` accanto a `Chr`, che restituisce `value->print()`

## 2. Descrizione e verify

- [x] 2.1 `nativi/builtin.cpl`: `func str Str(any value) pure native` con descrizione, parametro, ritorno ed esempi
- [x] 2.2 `testiFirme` in `verify.cpp`: `func str builtin.Str(any value)`; risultato non `nil`, nessun obbligo sull'argomento

## 3. Traduzione in C++

- [x] 3.1 `traduci.c`: genere di parametro "qualunque valore traducibile, anche nil" in `biTab` e in `chiamaBuiltin`; `Str` con `cpl2::rt::print`
- [x] 3.2 `Str` fra le espressioni generate da `traduci_casuali.py` e `contenitori_casuali.py`

## 4. Test

- [x] 4.1 `test/str_builtin.cpl` + `.out`: ogni tipo base, `nil`, contenitori annidati, enum, istanza, func, tipo; `Str(v)` uguale alla chiave di un dict; per nome (`Str(value := 1)`); senza argomenti; stampa della firma; in un `pre` e in una func `pure`; un nome `Str` del modulo e di una classe, con `builtin.Str`; errori in `try`: due argomenti, `"a" + 1`
- [x] 4.2 `test/native_auto.cpl` (int, float, bool, str, nil) e `test/native_contenitori.cpl` (array e dict, ricevuti e locali, annidati)
- [x] 4.3 Un caso in `test/verifica/`: `Str(x)` in una `str!` non lascia obblighi aperti (sono ovvi, quindi non elencati), anche con `x` `nil`
- [x] 4.4 `test/nomi_dict.out`: `builtin.Dict` ora contiene `Str`
- [x] 4.5 Le suite `runtest`, `native_test.sh`, `verify_test.sh`, `nativi_test.sh`, `repl_test.sh`; `Ir` di `fib(24)` e del ciclo di metodi: solo avvio

## 5. Documentazione

- [x] 5.1 `docs/tipi in cpl2.md` (2.3), `docs/moduli in cpl2.md` (4.3), `docs/librerie native in cpl2.md` (16)
- [x] 5.2 `docs/cpl2 per LLM.md`: `Str` al posto di `testo()`, e ricontrollo di tutti gli esempi
- [x] 5.3 `AGENTS.md`: `Str` nell'elenco dei built-in
