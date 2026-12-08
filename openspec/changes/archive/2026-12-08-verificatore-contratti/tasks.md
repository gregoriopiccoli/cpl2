# Tasks

## 0. Prerequisiti

- [x] 0.1 `interi-64-bit` e `interi-senza-trabocco` applicate e archiviate; Z3 installato (fatto: 4.13.3 in `/usr/bin/z3`); verifica: `z3 -version` risponde

## 1. Scheletro

- [x] 1.1 `verify.cpp`: opzioni con `cli.c` (`--all`, `--solver`, `--help`/`-h`), percorso con `.pcd` aggiunto, messaggi di errore ed exit 2; target `verify` nel Makefile con le dipendenze (`pcodes.h`, `pcodes.c`, `cli.c`); verifica: gli scenari di "Il programma verify"
- [x] 1.2 loader del `.pcd` e divisione in unità (D1); verifica: un'opzione di debug interna (non documentata) elenca le unità di `test/contratti.pcd` con nome e intervallo
- [x] 1.3 interfaccia al solver (D6): file temporaneo, `std::system`, lettura di `sat`/`unsat`/`unknown` e del modello; verifica: un obbligo banale vero e uno falso

## 2. Esecuzione simbolica

- [x] 2.1 valori a terna e costanti, variabili locali e di modulo, pila (D2); `LOAD_*`/`STORE_*`/`VAR_STORE`/`POP`, `INT_CONST`/`TRUE`/`FALSE`/`NIL`, pcode di tipo; ogni pcode non modellato produce un opaco; verifica: `assert 1 = 2` confutato, `assert 1 = 1` dimostrato
- [x] 2.2 aritmetica e confronti con gli obblighi `overflow`, `division by zero`, `operand` (D2, D3 "Errori"); verifica: gli scenari di "Obblighi aritmetici" e "Obblighi sugli operandi nil"
- [x] 2.3 salti e fusioni: `IF_FALSE`, `IF_AND`, `IF_OR`, `GOTO`, `LABEL`, `CASE` (D3); verifica: `maxi`, `ass` e uno `switch`
- [x] 2.4 ingresso/uscita delle unità: parametri, `PRE`, `POST`, `old.`, `STORE_RESULT`/`LOAD_RESULT`, `ASSERT`, `ASSUME` (D4); verifica: gli scenari di "Le funzioni si verificano una alla volta"
- [x] 2.5 obblighi `type` (D2, D4); verifica: gli scenari di "Obblighi di tipo"
- [x] 2.6 chiamate risolte e non risolte, effetti (D5); verifica: gli scenari di "Le chiamate risolte usano il contratto" e "Gli effetti delle chiamate"
- [x] 2.7 cicli (`while`, `repeat`, `for`, `for each`) e `try` (D3); verifica: gli scenari di "I cicli senza invariant"
- [x] 2.8 flag `approssimato` e `possible counterexample` (D3, D6); verifica: lo scenario di "Confutato solo se esatto"

## 3. Rapporto

- [x] 3.1 righe ordinate, `--all`, riepilogo, codice d'uscita (D7); verifica: gli scenari di "Il rapporto" e "Codice d'uscita"

## 4. Test e documentazione

- [x] 4.1 `test/verifica/`: una fixture per requisito (`aritmetica`, `nil`, `tipi`, `chiamate`, `cicli`, `contratti`...) con `.ver`; verifica: `verify_test.sh` le passa
- [x] 4.2 `test/verifica/controesempi.cpl` + `.out` (D8); verifica: ogni obbligo `refuted` delle fixture ha il suo caso e l'interprete fallisce con il messaggio atteso
- [x] 4.3 `verify_test.sh` (exit 2 senza Z3); verifica: `make && ./verify_test.sh` exit 0
- [x] 4.4 `./verify` su tutte le fixture di `test/` (compilate in una directory temporanea): nessun crash, nessun errore del solver; i `proved` controllati a campione; verifica: elenco dei conteggi annotato qui (136 file: 489 proved, 126 refuted, 523 not proved; nessun crash, nessun errore del solver; `unsupported`: 3 ABSTRACT, 2 COMMENT, 1 EVENT, 1 LOCAL, 1 parametri; le confutazioni controllate a mano sono tutte vere)
- [x] 4.5 `AGENTS.md`: sezione `verify` (uso, obblighi, D1-D7, pcode modellati, come aggiungerne uno, test); verifica: letta e coerente con `./verify --help`
- [x] 4.6 `make && ./runtest` e `./repl_test.sh`; verifica: exit 0 (il linguaggio non cambia)

## Workflow follow-up

- Il commit lo fa l'utente.
- Prossima change: `invariant` dei cicli (oggi `COMMENT`), che toglie gran parte dei `not proved`.
