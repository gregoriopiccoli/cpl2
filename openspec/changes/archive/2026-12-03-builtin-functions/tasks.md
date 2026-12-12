# Tasks

## 1. Dipendenza e dispatch delle chiamate per nome

- [x] 1.1 Verificare che `typecheck-option` sia gia' applicata: `grep -n "tipocheckOpzione" interpreter.cpp` deve trovare la variabile e la guardia in `checkTipo()`; se manca, fermarsi e applicare prima quella change — verifica: il grep trova almeno la dichiarazione e l'uso
- [x] 1.2 Registrare la linea di base di callgrind: compilare un `tmp/fib22.cpl` e un programma di sole chiamate di metodi posizionali, eseguirli con `valgrind --tool=callgrind ./interpreter ...` e annotare gli `Ir` — verifica: i due numeri di base sono scritti nel riepilogo della sessione
- [x] 1.3 In `cplobject.h` aggiungere `obj::callPerNome(int,interp&)` con l'errore `named parameters are allowed only calling proc, func or methods`; in `interpreter.cpp` rendere `procObj::callPerNome` un `override` e in `pcodeCallNamed::exec` chiamare `stack[sp-n]->callPerNome(n,interpreter)` — verifica: `make` e `./runtest` verdi, in particolare `named_parm` e `parm_default`
- [x] 1.4 Ripetere le misure di callgrind del punto 1.2 e confrontarle con la linea di base: gli `Ir` delle chiamate posizionali non devono aumentare — verifica: i due numeri nuovi sono `<=` quelli di 1.2

## 2. Abbinamento condiviso degli argomenti

- [x] 2.1 Estrarre da `procParm::initParmsPerNome` la funzione `abbinaArgomenti(interp&,int sp,int n,const vector<int>& nomi,const string& chiamato)` che restituisce `fonte[j]` (valore o `nullptr`), con gli stessi messaggi per nome sconosciuto, parametro doppio e troppi posizionali; usarla in `initParmsPerNome` senza cambiare il ciclo dei default — verifica: `make` e `./runtest` verdi, in particolare `named_parm` e `parm_default`
- [x] 2.2 Collaudare a mano gli errori dei parametri per nome su `test/named_parm_err.cpl`: compilarlo e verificare una chiamata alla volta (nome sconosciuto, parametro doppio, troppi posizionali) — verifica: i messaggi sono quelli attesi nei commenti del fixture

## 3. Protocollo dei built-in e nuovi built-in

- [x] 3.1 Aggiungere `nomiBuiltin`, `builtinArgs` (costruttore con `min`/`max`/`nomi`, `presente`, `booleano`, `intero`, `interoOpzionale`, `stringa`, `ritorna`) e le macro `BUILTIN_ARGS`/`BUILTINEND`/`BUILTIN`/`ARG_STR`/`RETURN_BOOL`/`RETURN_INT`/`RETURN_NIL`; togliere `cppFunc::getParms` e il commento `hello2`; ridefinire `hello` con `BUILTIN_ARGS(hello,0,0)` per non rompere i fixture mentre si migrano — verifica: `make` e `./runtest` verdi, con `hello` ancora usato da `nomi_bloccati` e `qualified_cache`
- [x] 3.2 Implementare `typecheck` con `BUILTIN_ARGS(typecheck,0,1,"on")`: legge `tipocheckOpzione`, lo scrive solo se `args.presente(0)`, restituisce il valore precedente — verifica: creare `test/typecheck_builtin.cpl` + `.out` (normalizza con `typecheck(false)` iniziale, poi interroga, accende, spegne, usa `on:=`, e infine assegna `"pippo"` a una `var int` a check spento) e `test/typecheck_builtin_err.cpl` di sola compilazione (check acceso dal builtin + assegnazione incompatibile, attesa nei commenti); `./runtest` verde
- [x] 3.3 Implementare `cercaOccorrenza` e i built-in `At`/`RAt` con `BUILTIN_ARGS(...,2,3,"find","source","occorrenza")`: indice 0-based, occorrenze sovrapposte, `-1` se assente, errore per `find` vuota e `occorrenza < 1` — verifica: creare `test/at.cpl` + `.out` (posizioni, seconda occorrenza, sovrapposte, stringa vuota, nessun match, nomi e misto) e `test/at_err.cpl` di sola compilazione (mancante, troppi, tipi sbagliati, `find` vuota, occorrenza non positiva, nome sconosciuto, parametro doppio, attese nei commenti); `./runtest` verde
- [x] 3.4 Eliminare `hello` e aggiornare i fixture che lo usavano: `nomi_bloccati` (metodo `typecheck` in `D` e attesa `D.typecheck`), `qualified_cache`, `thismodule`, `tm_uso` (`<typecheck: built-in function>`), `named_parm_err` (`x(y:=1)` e `typecheck(x:=true)`), `primo.cpl` — verifica: `./runtest` verde e `git grep -n "hello" -- '*.cpl' '*.out'` non trova piu' usi del built-in
- [x] 3.5 Aggiornare `AGENTS.md`: sostituire "The only builtin is `hello`" con il protocollo dei built-in (`BUILTIN_ARGS`/`builtinArgs`, parametri posizionali e per nome, tipi stretti, `RETURN_*`) e l'elenco `typecheck`/`At`/`RAt`; notare che `callPerNome` e' il nuovo ingresso delle chiamate con nomi — verifica: la sezione letta da sola descrive come si aggiunge un built-in e quali esistono

## 4. Integrazione e riconciliazione

- [x] 4.1 Aggiornare la Non-Goal di `openspec/changes/typecheck-option/design.md` ("Nessun modo di spegnere il check una volta acceso"): il built-in `typecheck` ora lo spegne, e la change `typecheck-option` va letta come prerequisito di questa — verifica: `grep -n "Nessun modo di spegnere" openspec/changes/typecheck-option/design.md` non trova piu' la frase o trova la versione aggiornata
- [x] 4.2 `make` completo e `./runtest` finale: tutti i test verdi, compresi `typecheck_builtin`, `at`, `nomi_bloccati`, `qualified_cache`, `thismodule`, `tm_uso` — verifica: `./runtest > /dev/null` esce 0
- [x] 4.3 Collaudo manuale del check acceso dal built-in: senza `-c`, eseguire un programma con `typecheck(true)` e poi `var int i` / `i := "pippo"`; con `-c`, eseguire `typecheck(false)` e la stessa assegnazione — verifica: nel primo caso il messaggio di rifiuto su stdout e il processo si interrompe; nel secondo l'assegnazione riesce e stampa `pippo`

## Workflow follow-up

- Archiviare la change dopo la revisione, con `typecheck-option` gia' archiviata: le spec `builtin-functions`, `named-parameters` e `type-checking` valgono come modificate.
- Verificare il risultato archiviato.
