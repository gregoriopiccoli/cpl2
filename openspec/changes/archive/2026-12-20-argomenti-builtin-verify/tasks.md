# Tasks

## 1. La tabella

- [x] 1.1 La tabella delle firme in `verify.cpp` (builtin, metodi di str/array/dict/tuple/date/datetime/clocktime/error, moduli math/time/file), con l'analisi delle firme e le annotazioni (risultato annullabile, non puro, modifica il ricevente); verifica: `VERIFY_FIRME=1 ./verify x` stampa tutte le firme
- [x] 1.2 `nomiBuiltin` ricavato dalla tabella; verifica: i `.ver` con l'obbligo `name x` non cambiano
- [x] 1.3 Il test di sincronia (`test/verifica/firme_builtin.cpl` e `verify_test.sh`); verifica: passa, e togliendo una riga dalla tabella fallisce nominando il built-in
- [x] 1.4 Commenti presso `BUILTIN_FUNC`/`RETURN_NIL` in `interpreter.cpp`; verifica: rilettura

## 2. Le chiamate

- [x] 2.1 `Val::builtin`: `LOAD` di un nome di builtin mai dichiarato, `BUILTIN_MOD` + `LOADX`, `LOADX` di un metodo su un genere esatto, `LOADX` sul simbolo di un modulo nativo; verifica: `VERIFY_UNITA` o un caso nel test
- [x] 2.2 `CALL n` su un built-in: obblighi `argument <p> of <f>`, `arguments of <f>`, default, `nil` dei mancanti; verifica: casi nel test
- [x] 2.3 Risultato tipizzato (annullabile solo `any` e `file.Open`), effetti solo per i non puri, il ricevente che perde gli elementi per i metodi che lo modificano; verifica: casi nel test

## 3. Test e documentazione

- [x] 3.1 `test/verifica/builtin.cpl` + `.ver`, le confutazioni con ingressi in `controesempi.cpl`; verifica: `./verify_test.sh`
- [x] 3.2 Rigenerare i `.ver` cambiati dopo aver controllato ogni riga nuova; verifica: `./verify_test.sh` passa
- [x] 3.3 `docs/verify in cpl2.md` (obblighi, chiamate, cosa non c'e'), `verify.cpl` (5.1 fatta, 3.x restano), `AGENTS.md`, `todo.md`; verifica: gli esempi danno l'output scritto
- [x] 3.4 `make && ./runtest && ./verify_test.sh && ./repl_test.sh`; verifica: tutti passati
