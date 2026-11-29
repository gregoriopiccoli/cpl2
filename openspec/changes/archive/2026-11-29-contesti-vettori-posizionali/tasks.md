# Tasks

## 1. Base di confronto

- [x] 1.1 `make && ./runtest` tutto verde sul codice attuale; annotare l'esito
- [x] 1.2 Compilare `fib.cpl` con le righe `fib(20)`/`fib(30)` attive in una copia di prova (non committata) e salvare il tempo di `./interpreter -b` come riferimento

## 2. Nuova rappresentazione in `contextObj`

- [x] 2.1 Sostituire `objs`/`types` con `valori`, `tipi`, `nomi` e `posizioni` (design D1) e aggiungere l'API posizionale `posizioneDi`, `aggiungi`, `slot`, `setSlot`, `tipoSlot`, `nomeSlot`, `dimensione`, `svuota` (D2), con commenti in italiano
- [x] 2.2 Riscrivere `add` (entrambe le forme), `loadDirect`, `store`, `isLocal`, `trace` e `print` sopra l'API; tipo assente = `theNil` (D3); verificare che `interpreter` compili
- [x] 2.3 Portare `builtInContainer::load/store` sull'API e verificare che `hello` funzioni ancora (`? hello` in un sorgente di prova)

## 3. Frame di proc/func/metodi

- [x] 3.1 `reclaim()` di `procVars`, `funcVars`, `methVars`, `methFuncVars` usa `svuota()`; verificare con `./runtest` (test con func ricorsive e metodi)
- [x] 3.2 `procParm`: togliere `prmOrder`, usare le posizioni in `initParms`, `tipoDi`, `print` e nei costruttori di `procType`/`funcType` (D4); verificare `test/parm_default` e la stampa delle firme (`<func ...(int n) ...>`)

## 4. Classi e istanze

- [x] 4.1 `classObj::loadDirect`, `expandBaseClasses`, `checkImplementClasses` sull'API, iterando per posizione (D6); verificare `test/t2_class` e gli errori di ereditarieta' su un sorgente di prova con un attributo ereditato da due basi
- [x] 4.2 `instanceObj::loadDirect/storeDirect/print` sull'API con materializzazione pigra via `aggiungi` (D5)
- [x] 4.3 Aggiungere `test/istanza_print.cpl` + `.out` con lo scenario della spec (letture `p.z`, `p.x`, poi `? p`) e verificare che passi con `./runtest`

## 5. Verifica complessiva e documentazione

- [x] 5.1 `grep -n 'objs\|types\[' interpreter.cpp` non trova piu' accessi alle vecchie mappe nei contesti (restano solo gli usi non legati a `contextObj`, es. `tupleType::types`)
- [x] 5.2 `make && ./runtest` tutto verde; `./interpreter --gc` su `test/q2` senza oggetti persi rispetto al punto 1.1
- [x] 5.3 `./interpreter -b` sulla copia di `fib` del punto 1.2: tempo non peggiore del riferimento oltre il rumore di misura; riportare i due numeri nel messaggio di commit
- [x] 5.4 `AGENTS.md`, sezione "Wiring": una riga sulla struttura dei contesti (vettori `valori`/`tipi`/`nomi` + mappa nome -> posizione, posizioni stabili e in coda, l'API posizionale da usare per i futuri `LOAD_LOCAL`/`LOAD_MODULE`)

## Workflow follow-up

- Commit (messaggio in italiano) con soli i sorgenti toccati, mai `git add -A`.
- Archiviare il change dopo la revisione.
- Change successivi secondo `purelexical.cpl` 15.4: layout condiviso, pcode posizionali per i locali, poi modulo, poi inline cache su `LOADX`.
