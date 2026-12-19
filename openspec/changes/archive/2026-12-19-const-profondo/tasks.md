# Tasks

## 0. Prima di tutto

- [x] 0.1 Con il compilatore di oggi (`0.0.2`): `test/pcd_vecchi/const_0_0_2.cpl`, `.pcd` e `.out` (array costante modificato, `Append` su un attributo costante, costante di blocco in un ciclo); `runtest` lo esegue

## 1. Versione del p-code

- [x] 1.1 `PCODE_VERSIONE` "0.0.3"; `loadPcd` con la tabella `{0.0.2, 0.0.3}` e la traduzione di `CONST`/`STORE_INIT` della `0.0.2` nei codici interni superficiali
- [x] 1.2 `verify` accetta `0.0.2` e `0.0.3`; messaggi `expected 0.0.3`
- [x] 1.3 Controllo: `--jit` ricompila un `0.0.2` con il `.cpl`; `asm` su entrambe; `generici_0_0_2.pcd` e `const_0_0_2.pcd` passano

## 2. Congelamento

- [x] 2.1 `obj::congela()` e le versioni di `arrayObj`, `dictObj`, `tupleObj`, `instanceObj`
- [x] 2.2 Il bit e i controlli nei mutatori di array e dict (`storeslice`, `Append`, `Insert`, `Remove`, `Clear`), errori freddi
- [x] 2.3 Istanze: copia privata del layout con `FLAG_COSTANTE`, messaggio in `erroreCostante`; verificare la cache di `LOADX`/`STOREX`
- [x] 2.4 `pcodeConst` e `pcodeStoreInit` con la forma profonda e quella superficiale
- [x] 2.5 Callgrind: `fib(22)`, ciclo di metodi, ciclo di `o.x :=`, ciclo di `a[i] :=`

## 3. Fixture

- [x] 3.1 `test/costanti.cpl`: il caso superficiale diventa errore nel `try`; contenuto annidato, alias preso prima, parametro, lettura permessa
- [x] 3.2 `test/costanti_classe.cpl`: istanza costante (metodo che scrive, scrittura esterna), attributo costante array
- [x] 3.3 `test/funzioni_pure.cpl`: la tabella costante letta da una funzione pura
- [x] 3.4 `runtest`, `verify_test.sh`, `repl_test.sh`, `jit_test`

## 4. Documentazione

- [x] 4.1 Manuali: dove e' descritto `const` (`docs/classi in cpl2.md` attributi costanti, `docs/contratti in cpl2.md` funzioni pure, `docs/moduli in cpl2.md`, `docs/generici in cpl2.md` se lo citano), "Cosa non c'è ancora"
- [x] 4.2 `AGENTS.md` ("Constants run", la versione del p-code `0.0.3` e la tabella delle versioni, "Kept p-code"), `todo.md` (45 fatta), note in `purelexical.cpl` 16 e `purefunctions.cpl`
