# Tasks

## 1. P-code e compilatore

- [x] 1.1 `pcodes.h`/`pcodes.c`: `P_INVARIANT 158`, `P_CLASS_INVARIANT 159`, `MAX_PCODE 159`
- [x] 1.2 `cpl2.gram`: `invariant_stm` con il messaggio, `invariant_apri` (contesto puro); rigenerare `cpl2.c`/`cpl2.h`
- [x] 1.3 `parser.c`: testa del corpo dei cicli (apertura alla EOL della riga di `while`/`for`/`for each`/`repeat`, chiusura alla prima istruzione), errore `'invariant' must be at the start of a loop body or in a class body`
- [x] 1.4 Spostamento degli invarianti di ciclo dopo `LABEL Ltest` (+ `LINE` della riga del ciclo); per `repeat` prima di `until` (senza `riscriviCoda`: le variabili del corpo non si vedono)
- [x] 1.5 Invariante di classe: funzione nascosta `invariant.<k>` (e `invariant.<k>.m`), `CLASS_INVARIANT "<k> <riga>"`; errore dentro un `with` di classe
- [x] 1.6 Controllo: tutti i fixture senza `invariant` compilano nello stesso p-code di prima

## 2. Interprete

- [x] 2.1 `pcodeAssert` con `P_INVARIANT` e i suoi messaggi; `makePCode`
- [x] 2.2 `CLASS_INVARIANT`, `cercaInvarianti`, `calcolaInvarianti`, `invariantiValgono` (`noinline`)
- [x] 2.3 Controllo dopo la costruzione (`costruisci`, ramo senza `Init`)
- [x] 2.4 Controllo all'uscita delle chiamate esterne di un metodo legato (chiamante interno = metodo della stessa istanza)
- [x] 2.5 `FLAG_INVARIANTE` sugli attributi, controllo dopo le scritture esterne (`STOREX` hit, `storeDirect`)
- [x] 2.6 Callgrind: `fib(22)`, ciclo di metodi, ciclo di `o.x :=`, prima e dopo

## 3. verify

- [x] 3.1 `CLASS_INVARIANT` no-op; `INVARIANT` fuori dalle teste: obbligo e ipotesi
- [x] 3.2 Teste dei cicli con invarianti: obbligo all'ingresso, havoc, ipotesi; obbligo a ogni salto all'indietro
- [x] 3.3 `test/verifica/invarianti.cpl` + `.ver` (il `post` di `conta` dimostrato, un invariante che non si conserva); `verify_test.sh`

## 4. Fixture

- [x] 4.1 `test/invarianti.cpl` + `.out`: classe (costruzione, metodi esterni e interni, scrittura esterna, ereditarieta', messaggio) e cicli (`while`, `for`, `for each`, `repeat`); errori a runtime nei `try`
- [x] 4.2 `test/invarianti_err.cpl`: errori di compilazione (posizione, `with`), un caso non preso con lo stderr atteso
- [x] 4.3 `runtest`, `verify_test.sh`, `repl_test.sh`

## 5. Documentazione

- [x] 5.1 `docs/classi in cpl2.md`, `docs/contratti in cpl2.md`, `docs/verify in cpl2.md`, `docs/leggi in cpl2.md` ("Cosa non c'è ancora"); esempi eseguiti
- [x] 5.2 `AGENTS.md` (paragrafo nuovo, "Don't assume a construct runs", conteggio dei pcode), `todo.md`, note in `purefunctions.cpl` e `typedhole.cpl`
