# Tasks

## 1. Interprete

- [x] 1.1 `classObj::posEq` e il controllo in `checkMetodiSpeciali()` (`Eq must be a func with one parameter`, `Eq cannot be generic`)
- [x] 1.2 `instanceObj::eq`: identita' senza `Eq`, altrimenti chiamata come `instanceObj::slice`; errore `Eq: the result is not a bool: <v>` (cold)
- [x] 1.3 `pcodeEq`/`pcodeNe` lasciano gli operandi sullo stack durante `eq`
- [x] 1.4 Callgrind: `fib(22)`, il ciclo di metodi e un ciclo di `i = 7` prima e dopo

## 2. verify

- [x] 2.1 `P_EQ`/`P_NE` con operando sinistro che puo' essere un'istanza: `effetti()` e risultato sconosciuto
- [x] 2.2 `test/verifica/uguaglianza_istanze.cpl` + `.ver` (un `Eq` che scrive una variabile di modulo: l'`assert` dopo non e' `proved`; un confronto fra int invariato); `verify_test.sh`

## 3. Fixture

- [x] 3.1 `test/metodi_speciali.cpl`: `Eq` proprio ed ereditato, `=`/`<>`, chiamata diretta, identita' senza `Eq`, `nil` che non chiama `Eq`; errori a runtime nei `try` (risultato non bool, errore dentro `Eq`, `1 = C()`)
- [x] 3.2 `test/metodi_speciali_err.cpl`: `proc Eq`, `Eq` con due parametri, `Eq` generico (dichiarazioni: in commento, verificate a mano)
- [x] 3.3 `test/leggi.cpl`: una legge con `p = q` fra istanze
- [x] 3.4 `runtest`, `verify_test.sh`, `repl_test.sh`

## 4. Documentazione

- [x] 4.1 `docs/classi in cpl2.md` (metodi speciali, "Cosa non c'è ancora"), `docs/tipi in cpl2.md` (confronti), `docs/leggi in cpl2.md` (togliere il limite dell'uguaglianza), `docs/verify in cpl2.md`; esempi eseguiti
- [x] 4.2 `AGENTS.md` (paragrafo dei metodi speciali e di `=`), `todo.md` (38 fatta, contatore)
