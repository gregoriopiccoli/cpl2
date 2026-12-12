# Proposal

## Why

Un campo o un nome di modulo oggi si legge e si scrive da qualunque punto con il punto
(`f.status := ...`, `q1.x`): non c'e' modo di proteggere lo stato interno di un oggetto o di un
modulo. Gli stati degli oggetti (`stati.cpl`, sezione 5.3) ne hanno bisogno: se `status` e' scrivibile
da fuori, ogni garanzia sugli stati si aggira con un assegnamento. La parola `local` esiste gia' nella
grammatica (dopo `var`/`const` e dopo i parametri di func/proc) ma `LOCAL` e' uno dei pcode non
implementati: un programma che la usa compila e poi si ferma con `pcode not implemented: LOCAL`.

## What Changes

- **Regola**: un nome dichiarato `local` (variabile, costante, func, proc, metodo) si raggiunge
  **solo come nome nudo**, mai con il punto.
  - In una classe: i metodi della classe e delle derivate lo usano con il nome nudo (`status`,
    `p()`); `o.x`, `altro.x`, **`this.x`**, `C.x` sono errori, in lettura e in scrittura. E' il
    `private` di Ruby: visibile alla classe e alle derivate, solo sull'istanza corrente.
  - In un modulo: il codice del modulo (anche le sue func) lo usa con il nome nudo; `q1.x`,
    `q1.x := ...`, `thismodule.x`, `q1.f()` sono errori, e **`from q1 import x`** pure.
  - `v.Dict` non elenca i nomi `local` (istanze, classi, moduli).
  - `inherited.m()` e `inherited()` raggiungono un metodo `local` della base: e' l'istanza corrente.
- **Errori a runtime**: `x is local to class m.C`, `x is local to module q1`.
- **Errori del compilatore** (contati): `this.x` e `thismodule.x` su un nome che lo scope sa `local`
  (`'x' is local: use the bare name`); `local` fuori dal livello di modulo o da un corpo di classe, o
  in un blocco (`'local' is allowed only at module level and in a class body`).
- **P-code**: `LOCAL` prende come operando i nomi a cui si applica (`LOCAL "a b"`), emesso dopo la
  dichiarazione (dopo `ENDFUNC`/`ENDPROC` per func e proc). Oggi `LOCAL` non ha operando e per le
  func finisce dentro il corpo; nessun `.pcd` esistente lo esegue con successo, quindi il cambio non
  rompe programmi che girano. Il p-code dei sorgenti senza `local` resta identico.
- **Costo**: nessun controllo nuovo sui nomi nudi e sulle chiamate; su `STOREX` lo stesso test di
  oggi (il bit `const` diventa un vettore di flag); su `LOADX` un test in piu' solo sull'hit della
  inline cache; tutto il resto su percorsi gia' lenti.

Fuori da questa change: la sola lettura tramite accessori (`var T x local` + `get_x`), `local` sui
parametri di tipo e sui template generici, il resto degli stati degli oggetti.

## Capabilities

### New Capabilities
- `local-names`: dichiarazione `local` e regola "solo nome nudo" per membri di classe e nomi di
  modulo, con i suoi errori a runtime e di compilazione.

### Modified Capabilities
- `defined-names`: `Dict` non elenca i nomi `local`.
- `interpreter-modules`: `from <modulo> import` rifiuta i nomi `local`.

## Impact

- `cpl2.gram` (azioni di `local`, `vardecl`, `funcdecl`, `procdecl`; rigenerare `cpl2.c`/`cpl2.h`),
  `parser.c` (nomi `local` nello scope, errori di compilazione).
- `interpreter.cpp`: `layout` (flag al posto di `costante`), `pcodeLocal`, `LOADX`/`STOREX`, `FROM`,
  `NOMI`, `expandBaseClasses`, `classObj`/`moduleObj`/`instanceObj` sul ramo per nome.
- `verify.cpp`: `LOCAL` diventa un no-op (oggi ferma l'unita' come `unsupported`).
- `AGENTS.md`: la lista dei pcode non implementati e una sezione su `local`.
- Fixture nuove: `test/nomi_locali.cpl` (+ modulo `test/nomi_locali_mod.cpl`), `test/nomi_locali_err.cpl`.
