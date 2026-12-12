# Tasks

## 1. Misure di riferimento

- [x] 1.1 Prima di toccare il codice, misurare con callgrind l'`Ir` di `fib(22)` e di un ciclo di chiamate di metodo, salvare i `.pcd` di ogni fixture di `test/` (per il confronto con `cmp`); verifica: numeri e copie nel scratchpad

## 2. Pcode e compilatore

- [x] 2.1 `pcodes.h`/`pcodes.c`: `P_GENERIC_CLASS` 145, `P_GENERIC_INST` 146, `P_LOAD_PARTIPO` 147, `MAX_PCODE` 147, testi in `initpcodetxt()`; verifica: `make` ricompila `asm`, `compiler`, `interpreter`
- [x] 2.2 `cpl2.gram` + `parser.c`: le azioni di `generic_par` registrano nome e numero di vincoli in `parserState`; `classname` emette `GENERIC_CLASS "mia T:0 U:1"` se ci sono parametri (altrimenti `CLASS` come prima), dichiara i parametri nello scope della classe come costanti e li annota in `scope::partipo`; `funcname`/`procname` con parametri emettono il `COMMENT` di prima; verifica: `./asm` di `class [T<a>, U] mia` mostra `LOAD a`, `GENERIC_CLASS mia T:1 U:0`; `func [T] int f()` ha ancora il `COMMENT`
- [x] 2.3 `targ_list` con `%type {int}`; `nomtipo`/`btype ::= dottedid LSQ targ_list RSQ` emettono `GENERIC_INST n` al posto del `COMMENT`; verifica: `./asm` di `var mia[int, str] x` mostra `GENERIC_INST 2`
- [x] 2.4 Regole delle espressioni (`kwt`, `ref ::= ref LSQ kwt RSQ`, `ref LSQ kwt COMMA targ_list RSQ`, `ref LSQ expr COMMA targ_list RSQ`) con `GENERIC_INST`; rigenerare `cpl2.c`/`cpl2.h`; verifica: lemon esce con 0 senza conflitti, `mia[int](3)` e `coppia[punto, int]` compilano
- [x] 2.5 `emitAccessoNome`: un parametro di tipo della classe racchiudente, non locale, in uno scope di funzione direttamente sopra la classe emette `LOAD_PARTIPO "<classe> <T>"`; un'assegnazione è `'T' is a constant and cannot be assigned`; verifica: `./asm` di un metodo che legge `T` e dei tipi dei suoi parametri, errore di compilazione per `T := int`
- [x] 2.6 Il p-code dei sorgenti senza generici non cambia; verifica: `cmp` di ogni `.pcd` di `test/` con le copie di 1.1

## 3. Template e istanziazione nell'interprete

- [x] 3.1 `templateObj` (D2): campi, `trace`, `print` `<generic class m.mia[T]>`; `pcodeGenericClass`: toglie i vincoli, crea e dichiara il template come costante, salta fino a `ENDCLASS`; `case P_GENERIC_CLASS` in `makePCode`; verifica: `class [T] mia(T)`, `end`, `? mia` stampa `<generic class m.mia[T]>`
- [x] 3.2 `istanzia` (D3): controlli (numero, tipo, vincoli), cache strutturale, classe con nome lungo e parametri come primi membri costanti in `parametriTipo`, inserimento in cache prima del corpo, `run()` annidata con la guardia di `pc`/`prg`/`context`/`stop`/`pending_class`/`saved_ctx`/`istanziando`, `ENDCLASS` che si ferma con `istanziando`, rimozione dalla cache se il corpo fallisce; verifica: `var mia[int] m := mia[int](3)` con `-c`, `? m.x, " ", m, " ", m.T`
- [x] 3.3 `pcodeGenericInst` (`case P_GENERIC_INST`), `templateObj::slice`, `templateObj::call` (errore "is generic"), `classObj::slice` (`is not generic`); verifica: gli scenari di "Istanziazione nelle espressioni" e "Argomenti di tipo sbagliati"
- [x] 3.4 `INHERIT`/`IMPLEMENTS` controllano che le basi siano classi (template: "is generic"; altro: `class <c>: <v> is not a class`); verifica: `class C(mia)` e `class [T] mia(T)` con `mia[int]`
- [x] 3.5 `staIn`/`checkTipoLento`/`CASE_TYPE`: un template come tipo dà "is generic" con `-c` e con `is`, niente senza `-c`; verifica: `(1 is mia)` in un `try`
- [x] 3.6 Fixture `test/classi_generiche.cpl` + `.out` per i requisiti di template, istanziazione, identità, parametri nel corpo, membro costante, espressioni, nodo ricorsivo, con i casi di errore a runtime in fondo dentro `try`/`catch` (convenzione errori-nei-test); `test/classi_generiche_err.cpl` compile-only con `class C(mia)` non preso e gli errori di compilazione nei commenti; verifica: `./runtest` passa

## 4. Parametri lessicali, ereditarietà, inherited

- [x] 4.1 `classeDelTemplate(istanza, template)` e `pcodeLoadPartipo` (D5), con il ramo senza istanza per nome e l'errore di ambiguità; verifica: gli scenari di "Il parametro di tipo nei metodi è lessicale" (derivata con un `T` diverso, due basi generiche, `var T y := 1` su `mia[float]`)
- [x] 4.2 `expandBaseClasses` per i parametri di tipo (D6); verifica: gli scenari di "Ereditarietà da un'istanziazione" e `class X(A[int], B[str])` senza errore di conflitto
- [x] 4.3 `pcodeLoadInherited` con un template (D7); verifica: lo scenario di `inherited` in una generica derivata e una chiamata qualificata `base.nome()` in un metodo di `class [T] der(base[T])`
- [x] 4.4 Vincoli all'istanziazione; verifica: gli scenari "vincolo rispettato" e "vincolo violato"
- [x] 4.5 Template importato da un modulo (`test/classi_generiche_mod.cpl` con `.out` vuoto) e istanziazione dentro il corpo di un'altra classe; verifica: `gm.mia[int]().da()` stampa `gm`, `class C(mia[int])` con dentro `var lista[str] l`
- [x] 4.6 Aggiungere ai fixture del gruppo 3 i casi di 4.1-4.5; verifica: `./runtest` passa

## 5. Sintassi esistente, verify, documentazione

- [x] 5.1 Aggiornare `test/generici_vincoli.cpl` (commento iniziale e note: le classi ora girano) e gli scenari di `generic-syntax`; verifica: compila (compile-only) e i casi del requisito modificato si comportano come la spec
- [x] 5.2 `verify.cpp`: `GENERIC_CLASS` come `CLASS` nella divisione in unità (e i vincoli tolti nell'unità del modulo), righe di `effetto()` per `GENERIC_INST` e `LOAD_PARTIPO`; `test/verifica/classi_generiche.cpl` + `.ver`; verifica: `./verify_test.sh` passa
- [x] 5.3 Callgrind: `Ir` per chiamata di `fib(22)` e del ciclo di metodi uguale a 1.1; verifica: numeri confrontati
- [x] 5.4 `AGENTS.md` (paragrafo sulle classi generiche, pcode implementati e lista `COMMENT`, `MAX_PCODE`), `docs/classi in cpl2.md` (sezione sulle classi generiche), `docs/tipi in cpl2.md` (classi generiche come tipi, tolte da "cosa non c'è"); verifica: gli esempi della documentazione girano con `./interpreter -c`
- [x] 5.5 Integrazione: `make`, `./runtest`, `./verify_test.sh`, `./repl_test.sh`, `openspec validate --specs --strict`; verifica: tutto passa

## Workflow follow-up

- Archiviare la change dopo la revisione dell'utente (`openspec archive classi-generiche`).
