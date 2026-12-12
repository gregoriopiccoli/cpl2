# Tasks

## 1. Misure di riferimento

- [x] 1.1 Prima di toccare il codice, misurare con callgrind l'`Ir` di `fib(22)` e di un ciclo di chiamate di metodo, salvare i `.pcd` di ogni fixture di `test/` (per il confronto con `cmp`); verifica: numeri e copie nello scratchpad

## 2. Pcode e compilatore

- [x] 2.1 `pcodes.h`/`pcodes.c`: `P_GENERIC_FUNC` 148, `MAX_PCODE` 148, testo in `initpcodetxt()`; verifica: `make` ricompila `asm`, `compiler`, `interpreter`
- [x] 2.2 `cpl2.gram` + `parser.c` (D1): l'azione di `generic` emette `GENERIC_FUNC "T:0 U:1"` se lo scope in cima è il modulo, altrimenti il `COMMENT` di prima; i parametri di tipo restano disponibili per `funcname`/`procname`; rigenerare `cpl2.c`/`cpl2.h`; verifica: lemon esce con 0 senza conflitti, `./asm` di `func [T<a>] T f()` al modulo mostra `LOAD a`, `GENERIC_FUNC T:1`, in una classe il `COMMENT`
- [x] 2.3 `parser.c` (D4): `funcname`/`procname` copiano i parametri di tipo in `scope::partipo` della funzione; `emitAccessoNome` emette `LOAD` per nome per un parametro di tipo non locale; `T := ...` è `'T' is a constant and cannot be assigned`; un `var`, parametro o variabile di ciclo di nome `T` è `'T' is a type parameter and cannot be declared`; verifica: `./asm` di un corpo che legge `T` con un `var int T` nel modulo (niente `LOAD_MODULE T`), gli errori di compilazione
- [x] 2.4 Il p-code dei sorgenti senza func o proc generiche non cambia; verifica: `cmp` di ogni `.pcd` di `test/` con le copie di 1.1 (atteso diverso solo `test/generici_vincoli.pcd`)

## 3. Template e istanziazione nell'interprete

- [x] 3.1 `templateObj` con il genere (D2): cache `{argomenti, risultato, contesto}`, `trace`, `print` `<generic func m.f[T]>`, messaggi con `class`/`func`/`proc`; le classi generiche invariate; verifica: `./runtest` (i fixture `classi_generiche*` passano ancora)
- [x] 3.2 `pcodeGenericFunc` (D1): toglie i vincoli, trova `FUNC`/`PROC` e la sua fine, dichiara il template come costante, salta; `case P_GENERIC_FUNC` in `makePCode`; verifica: `func [T] T primo(array[T] a)` e `? primo` stampa `<generic func m.primo[T]>`; `proc [T] p(nonce x)` non ferma la dichiarazione
- [x] 3.3 `contestoTipi` ed `eseguiFirma` (D3): contesto dei parametri con il modulo come `superlevel` e `getName()` del modulo, esecuzione in un `interp` nuovo con `eseguiProgramma` e il flag `dichiarando` (in fondo ai campi di `interp`) che ferma la `run()` dopo `FUNC`/`PROC`, nome stampato `max[int]`, cache solo se riesce; verifica: gli scenari di "L'istanziazione esplicita produce una func o proc vera" e "Le istanziazioni sono in cache"
- [x] 3.4 `GENERIC_INST`, `slice` e `call`/`callPerNome` sul template di funzione; `GENERIC_INST` su una func/proc normale dà `func m.f is not generic`; verifica: gli scenari di "Errori di istanziazione"
- [x] 3.5 `T` e ricorsione nel corpo; verifica: gli scenari di "I parametri di tipo nel corpo" e "Nel corpo il nome della funzione è la stessa istanziazione", e un template importato da un altro modulo
- [x] 3.6 `moduloPerPosizione` attraverso il contesto trasparente (D5), solo nel ramo che fallisce; verifica: con un contatore temporaneo (o callgrind) un nome del modulo letto nel corpo di una generica non passa per nome, la ricorsione resta corretta

## 4. Test, verify, prestazioni

- [x] 4.1 Fixture `test/funzioni_generiche.cpl` + `.out` per tutti i requisiti di `generic-functions`, con i casi di errore a runtime in fondo dentro `try`/`catch`; `test/funzioni_generiche_mod.cpl` (template importato) con `.out` vuoto; `test/funzioni_generiche_err.cpl` compile-only con il caso non preso e gli errori di compilazione nei commenti; aggiornare `test/generici_vincoli.cpl` (le func del modulo ora girano, il metodo generico no); verifica: `./runtest` passa
- [x] 4.2 `verify.cpp` (D6): `GENERIC_FUNC` nella divisione in unità e in `effetto()`, l'unità della funzione con `T` sconosciuto; test `test/verifica/funzioni_generiche.cpl` + `.ver`; verifica: `./verify_test.sh` passa
- [x] 4.3 Callgrind: `Ir` di `fib(22)` e del ciclo di metodi uguali a 1.1 (o differenza spiegata dal disassemblato); misurare anche un ciclo che chiama un'istanziazione assegnata a una variabile; verifica: numeri nel rapporto finale

## 5. Documentazione e chiusura

- [x] 5.1 `AGENTS.md` (paragrafo sulle func generiche, conteggio dei pcode implementati e lista del `COMMENT`, `MAX_PCODE` 148), `docs/tipi in cpl2.md`, cenno in `docs/classi in cpl2.md` (sezione "Cosa non c'è ancora": restano i metodi generici); verifica: gli esempi della documentazione girano come scritto
- [x] 5.2 `make`, `./runtest`, `./verify_test.sh`, `./repl_test.sh`, `jit_test`, `openspec validate --specs --strict`; verifica: tutto verde
