## Why

`from <modulo> import <nomi>` compila ma si ferma a runtime con `pcode not implemented: FROM`.
Il compilatore fa gia' quasi tutto: emette il nome del modulo, i nomi e `FROM N`, e dichiara i
nomi nello scope del modulo, cosi' gli usi successivi sono gia' `LOAD_LOCAL <nome> <pos>`. Manca
l'esecuzione del p-code, e la lista accetta per errore nomi puntati (`from a import b.c`).

## What Changes

- Nuova esecuzione di `FROM N` (nessun p-code nuovo): carica il modulo come `import` (cache,
  moduli nativi, percorso relativo), e per ciascuno degli N nomi, nell'ordine della lista,
  dichiara nel contesto corrente lo stesso nome con il **valore** e il **tipo dichiarato** che
  ha nel modulo. E' una **copia**: assegnare il nome nell'importatore non cambia il modulo, e
  viceversa.
- `from a import x` **non** crea il simbolo `a`.
- Si importano solo i nomi **dichiarati** nel modulo (non i built-in visibili da li'); un nome
  importato a sua volta dal modulo vale (ri-esportazione).
- Errori: modulo non caricabile `import failed: <modulo>`; nome assente o non ancora
  inizializzato nel modulo `from <modulo>: name '<nome>' not found`; nome gia' presente nel
  contesto `name already in context`.
- **BREAKING (sintassi):** la lista dopo `import` accetta solo nomi semplici: `from a import b.c`
  diventa un errore di sintassi. Il nome del modulo resta puntato (`from a.b import x`).
- Non inclusi: `as`, `from a import *`.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `interpreter-modules`: nuovi requisiti per `from ... import ...`.

## Impact

- `cpl2.gram` (lista dei nomi di `from`) e `cpl2.c`/`cpl2.h` rigenerati.
- `interpreter.cpp`: `pcodeFrom` e il `case P_FROM` in `makePCode`; `pcodeinterp.h` per la
  dichiarazione della classe.
- Fixture nuove in `test/`; `AGENTS.md` (sezione import e "Don't assume a construct runs").
