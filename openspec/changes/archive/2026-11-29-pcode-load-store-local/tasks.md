# Tasks

## 1. Base di confronto

- [x] 1.1 `make && ./runtest` verde; tempo di `./interpreter` su una copia di `fib.cpl` con `? fib(32)` (5 esecuzioni) salvato come riferimento, insieme a una copia del binario attuale

## 2. I due pcode nell'interprete

- [x] 2.1 `pcodes.h`: `P_LOAD_LOCAL 118`, `P_STORE_LOCAL 119`, `MAX_PCODE 119`; `pcodes.c`: `pcodetxt` per entrambi; `touch asm.c && make` e verificare con `./asm` su un `.pcd` scritto a mano che compaiano i nomi
- [x] 2.2 `pcodeinterp.h`/`interpreter.cpp`: `pcodeLoadLocal`/`pcodeStoreLocal` (nome internato + `pos`, operando `<nome> <pos>`, design D2), `exec()` con verifica e ripiego per nome (D1, D5), `case` in `makePCode`; verificare con un `.pcd` scritto a mano che posizione giusta, posizione sbagliata e posizione oltre la fine diano lo stesso output di `LOAD`/`STORE`
- [x] 2.3 Percorso veloce: `p_load_local`/`p_store_local` in `pcodejump[]`; ripetere la verifica 2.2

## 3. Scope nel compilatore

- [x] 3.1 `parser.c`: struttura `scope` e pila in `parserState`, `scopeApri`/`scopeChiudi`/`scopeDichiara`/`scopePosizione`/`emitLoadNome`/`emitStoreNome` (D3), liberazione a fine `parse()` anche dopo errori; commenti in italiano
- [x] 3.2 `cpl2.gram`: azioni della tabella D4 (func/proc con forma `ABSTRACT`, class, parametri, `var_list`, `import` con l'ultimo componente, `ref`, `dottedid`, `for_head`, `aexpr`); rigenerare `cpl2.c`/`cpl2.h` con `lemon` (nessun conflitto), `make`
- [x] 3.3 Verificare con `./asm` gli scenari di compilazione della spec: parametri, `var` dopo i parametri, nome del modulo, uso prima della dichiarazione, livello di modulo e di classe, piu' nomi nello stesso `var`, metodi della stessa classe, variabile di un `for`, assegnamento a un campo da un metodo, `i := i+1`

## 4. Test

- [x] 4.1 `test/local_access.cpl` + `.out`: func ricorsiva, proc con `var` e assegnamenti, `var` in un ramo `if` non eseguito seguito dalla lettura di un nome successivo, metodo che legge/assegna un campo e un locale, parametro con default, promozione `float`; `./runtest` verde (gira con `--typecheck`)
- [x] 4.2 Aggiornare i blocchi di p-code atteso nei commenti delle fixture che contengono funzioni (`grep -l 'LOAD' test/*.cpl`, es. `test/parm_default.cpl`), confrontandoli con `./asm`
- [x] 4.3 Caso di rifiuto `i := "a"` in una proc aggiunto a `test/type_check_err.cpl` (compile-only) e verificato a mano con `./interpreter --typecheck`: stesso messaggio di `STORE`

## 5. Verifica complessiva e documentazione

- [x] 5.1 `make && ./runtest` verde; `.pcd` compilati col vecchio compilatore (es. `test/q1.pcd`) eseguiti dal nuovo interprete con lo stesso output
- [x] 5.2 Tempo su `fib(32)` con il nuovo binario contro il riferimento di 1.1 (5 esecuzioni ciascuno); riportare i numeri
- [x] 5.3 `AGENTS.md`: i due pcode (operando `<nome> <pos>`, verifica con ripiego, nel percorso veloce), la pila di scope del compilatore in "Wiring", la nota sui `.pcd` vecchi

## Workflow follow-up

- Commit (in italiano) con soli i sorgenti toccati, compresi `cpl2.c`/`cpl2.h` rigenerati.
- Archiviare il change dopo la revisione.
- Passo successivo: frame pre-dimensionato con layout condiviso (hoisting), che toglie la verifica e gli inserimenti in mappa a ogni chiamata.
