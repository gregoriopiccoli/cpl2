# Tasks

## 1. Il catch non sovrascrive una variabile non sua

- [x] 1.1 `parser.c` `catchApri`: dichiarare nello scope `e` e poi il nome nascosto `catch.<e>` (solo se `e` non c'e' gia')
- [x] 1.2 `pcodeCatch`: interno di `catch.<e>` al caricamento; `e` gia' dichiarato senza `catch.<e>` -> `name already in context`; prima dichiarazione: `e` e poi `catch.<e>`
- [x] 1.3 `makeProcOrFunc`: nel layout `e` e poi `catch.<e>` per ogni `CATCH`
- [x] 1.4 `test/eccezioni.cpl`/`.out`: i due scenari nuovi della spec (catch su una `var`, `var` dopo un catch)
- [x] 1.5 Callgrind: `fib(22)` e ciclo di metodi invariati per chiamata

## 2. Conversione dei casi A (per ogni file: casi in fondo al file base, `.out` rigenerato e confrontato con le attese dei commenti, D4; `x_err.cpl` ridotto a B, C e un caso D)

- [x] 2.1 int_div, index_bounds, at, typecheck_builtin
- [x] 2.2 array_methods, dict_methods, str_methods, date_methods, datetime_methods, datetime, time_mod
- [x] 2.3 named_parm, variadici, referenza, contratti, assert
- [x] 2.4 for, foreach, frame_layout
- [x] 2.5 type_check, typed_containers, class_types, func_types, with_types
- [x] 2.6 metodi_speciali (le prove; le forme sbagliate di Init/Slice/Storeslice restano: B)
- [x] 2.7 from (`x := "s"`, `? from_mod.x` in `from_uso`; il resto e' B), type_alias, nomi_bloccati, eccezioni: controllare che non abbiano casi A e aggiornare il commento di testa

## 3. Verifica

- [x] 3.1 Ogni differenza fra messaggio prodotto e attesa del vecchio commento annotata (modulo, riga) o segnalata come difetto
- [x] 3.2 `make && ./runtest` tutto verde
- [x] 3.3 `AGENTS.md`: regola del catch nel paragrafo delle eccezioni; sezione Tests: dove stanno i casi di errore (file base) e cosa resta in `x_err.cpl`
