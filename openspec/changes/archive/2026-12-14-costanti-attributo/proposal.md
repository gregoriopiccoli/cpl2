# Proposta: attributi costanti

## Why

La change costanti-classe ha reso `const` nel corpo di una classe una costante **della classe**,
calcolata una volta alla costruzione della classe. Non era quello che serviva: `const int i :=
f()` deve comportarsi come `var int i := f()`, cioè valutare l'inizializzatore **per ogni
istanza**, e in più impedire che l'attributo sia riassegnato dopo. Con la semantica attuale ogni
istanza vede lo stesso valore (`q.cpl`: `aaa().i` stampa sempre `0`, `aaa().ii` `3` e poi `4`).

## What Changes

- `const <tipo> <nome> := <valore>, ...` nel corpo di una classe, fuori dai metodi, dichiara un
  **attributo costante**: l'inizializzatore gira per ogni istanza, prima di `Init`, nell'ordine del
  testo insieme a quelli dei `var`, con le stesse regole (vede `this`, gli attributi precedenti, i
  metodi, i nomi del modulo, i parametri di tipo; un errore ferma la costruzione).
- Dopo l'inizializzazione l'attributo non si assegna più: `x := ...` in un metodo (anche in `Init`)
  è un errore di compilazione, `o.x :=`, `this.x :=`, `C.x :=` un errore a runtime, come oggi.
- Letto dalla classe (`C.x`) vale `nil`, come un attributo `var`.
- Il resto resta come in costanti-classe: valore obbligatorio nella dichiarazione, `local`,
  ereditato come attributo e non ridefinibile, vietato dentro un `with` (il messaggio diventa
  `a constant attribute cannot be inside a with`).
- Nuovo pcode `STORE_INIT` (153), emesso solo dentro il metodo nascosto `campi.init`: la sola
  scrittura che ignora il flag di costante.
- **BREAKING**: `const` in una classe non è più calcolato una volta per la classe; `C.x` vale
  `nil`. La change costanti-classe è di oggi e nessuna fixture al di fuori della sua dipende da lei.

## Capabilities

### New Capabilities

Nessuna.

### Modified Capabilities

- `constant-variables`: i requisiti delle costanti di classe diventano quelli degli attributi
  costanti (valutazione per istanza, valore dalla classe `nil`, messaggio del `with`).

## Impact

- `parser.c`: `varInitApri`/`varInitChiudi` (una `const` di classe va in `campi.init` con
  `STORE_INIT`, e `CONST` nel corpo della classe), messaggio del `with`.
- `pcodes.h`/`pcodes.c`: `P_STORE_INIT` 153, `MAX_PCODE` 153.
- `interpreter.cpp`/`pcodeinterp.h`: `pcodeStoreInit`, `instanceObj::inizializzaCostante`.
- `verify.cpp`: riga in `effetto()` (opaco, come le altre scritture per nome).
- Nessun cambio di `PCODE_VERSIONE`: solo un pcode in più, che un `.pcd` precedente non contiene.
- Fixture: `test/costanti_classe.cpl` (+ `.out`) e `test/costanti_classe_err.cpl` riscritti.
- Documentazione: `AGENTS.md`, `classi.cpl` §2, `purelexical.cpl` 16.2, `deptypes.cpl` §2.
