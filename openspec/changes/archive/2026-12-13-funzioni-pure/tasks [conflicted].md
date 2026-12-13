# Tasks

## 1. Misure di partenza

- [ ] 1.1 Prima di toccare il codice salvare il p-code di tutte le fixture di `test/` e misurare con callgrind `fib(22)` e un ciclo di chiamate di metodi; annotare gli `Ir` e il disassemblato di `procObj::call`

## 2. Pcode e formato della CALL

- [ ] 2.1 Aggiungere `PURE` (152) in `pcodes.h` (`MAX_PCODE` 152) e in `pcodes.c`; verificare con `make` che `asm` stampi `PURE`
- [ ] 2.2 In `pcodeinterp.h` far riconoscere a `leggiOperandoCall` la lettera `P` (`CALL_PURA`) e a `operandoCall` scriverla; verificare che `CALL 1 PP` e `CALL 1 X` restino `<file> has errors!`

## 3. Compilatore

- [ ] 3.1 `TOK_PURE` (parola riservata `pure`, riga in `testiToken[]`); in `cpl2.gram` il nonterminale `modif_funz` (`LOCAL`/`PURE` in qualunque ordine, ripetizione contata come errore) al posto di `local` in `funcdecl`/`procdecl`; rigenerare `cpl2.c`/`cpl2.h` e verificare lemon senza conflitti e il p-code delle fixture identico
- [ ] 3.2 `funzionePura`: segnare lo scope (`scope::pura`), rifiutare i parametri per referenza già dichiarati; `corpoApri` emette `PURE` prima di `STATE_PRE`; verificare con `./asm` un metodo puro dentro un `with` con `pre` e `old`
- [ ] 3.3 Nonterminali `pre_apri`, `assert_apri`, `assume_apri` e `post_apri` che alzano `parserState::inContratto`; `scope::chiamatePure` posto da `withClasseApri`; `emitCall(parserState*, int)` aggiunge `P` nei contesti puri (ordine `N S P`); verificare con `./asm` `CALL 1 P`, `CALL 3 NP`, `CALL 1 SP` e che le chiamate fuori dai contesti puri e i costruttori tipizzati non cambino
- [ ] 3.4 Controlli delle letture in `emitAccessoNome` per una funzione pura (locali, membri della classe, `cost`/`est` del modulo, variabile di modulo come errore) e lista `puriDifferiti` controllata a fine sorgente accanto a `inserisciClassUse`
- [ ] 3.5 Controlli delle scritture in `controllaAssegnabile` e in `controllaStoreX` (`this.x :=`), di `@v` in `par_expr ::= AT ID`, di `?` in `print_stm`, di `THISMODULE`/`this` fuori dalle classi; verificare messaggi, righe e colonne in `test/funzioni_pure_err.cpl` (compile-only, attesi nei commenti) controllando a mano il codice d'uscita

## 4. Interprete

- [ ] 4.1 `procObj::pura` posto da `makeProcOrFunc` quando il corpo contiene `PURE`, copiato da `methObj`/`methFuncObj`/`unbound*`; `pcodePure` (no-op) e il suo `case` in `makePCode`
- [ ] 4.2 Virtuale `obj::chiamataPura()` con le risposte di `procObj`, `cppFunc`, `metodoLegato`, `arrayType`, `dictType`, `classObj`, `templateObj`, `templateLegato`, `inheritedObj`; il flag di `pcodeGenericFunc` nel `templateObj`
- [ ] 4.3 `bi_puro` nelle macro dei built-in, `false` per `time`, `file`, `File` e `typecheck`
- [ ] 4.4 `pcodeCallPura` (`P_CALL_PURA` 252) che avvolge la `CALL` costruita senza `P` e `erroreNonPuro` (`noinline`/`cold`, `<nome> is not pure`); `makePCode` la sceglie con `P`
- [ ] 4.5 In `expandBaseClasses` l'errore `class <m>.<C>: <f> redefines a pure method and must be pure` (anche per i template di metodi generici)

## 5. verify

- [ ] 5.1 `PURE`: riga in `effetto()`, no-op in `passo()`, saltato nella testa in `dividiInUnita`; `P` non impedisce la risoluzione; verificare con `VERIFY_UNITA=1` testa e coda di una funzione pura con `pre`/`post`

## 6. Test

- [ ] 6.1 `test/funzioni_pure.cpl` + `.out`: func, proc, metodo puro che legge campi, `pure local`, ricorsione mutua, generico puro, parametro di tipo funzione, built-in puri, contratti e `assert` con funzioni pure, costruttore di classe; in fondo i casi a runtime in `try`/`catch` (`is not pure` da corpo puro, `assert`, `pre`, `post`, `assume`, condizione di `with`, `typecheck`, `time.Milliseconds`, ridefinizione non pura)
- [ ] 6.2 Aggiornare le fixture che chiamano funzioni non pure nei contesti puri: `test/stati_classi.cpl` (condizioni dei `with`, `pre` dei metodi) e i 4 `assert` di `test/verifica/` (`funzioni_generiche`, `classi_generiche`, `metodi_generici`); controllare che `.out` e `.ver` restino uguali
- [ ] 6.3 `test/verifica/funzioni_pure.cpl` + `.ver` con z3 (una funzione pura con `pre` chiamata dal modulo: `pre of f` proved, nessun `unsupported`)
- [ ] 6.4 Eseguire `make && ./runtest` (tutti passati), le verifiche di `test/verifica/` a mano con z3 e `controesempi.cpl`, e confrontare il p-code di tutte le fixture con quello salvato in 1.1 (differenze solo dove ci sono contratti, `assert`, `assume`, `with` di classe con chiamate o `pure`)
- [ ] 6.5 Eseguire senza ricompilare un `.pcd` scritto prima del cambio (salvato in 1.1) con un `assert` che chiama una funzione non pura: stesso output di prima

## 7. Costi

- [ ] 7.1 Callgrind su `fib(22)` e sul ciclo di metodi: stessi `Ir` per chiamata di 1.1 e stesso disassemblato di `procObj::call`; misurare anche il costo di una chiamata `P` in un `assert` in un ciclo

## 8. Documentazione

- [ ] 8.1 `AGENTS.md`: paragrafo "Pure functions" (sintassi, controlli, flag `P`, `PURE`, built-in non puri, costi, cosa non è fatto), conteggio dei pcode (`makePCode`), flag `P` nel paragrafo dei parametri per nome, `class-states` aggiornato
- [ ] 8.2 `stati.cpl` (5.8 proposta 2, 8.k, sezione 9) e `purefunctions.cpl` (nota in testa sullo stato) aggiornati

## Workflow follow-up

- Archiviare la change dopo la revisione (le commit le fa l'utente).
