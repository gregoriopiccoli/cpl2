# Proposal

## Why

`type` e' gia' nella grammatica (`typedecl ::= TYPE type ID`) ma compila solo a
`COMMENT "da fare user type ..."`: ogni riga `type ...` produce un `.pcd` che a runtime termina
con `pcode not implemented`. Manca quindi il modo di dare un nome a un tipo e riusarlo
(`type array[int] int_a`), nonostante il resto del meccanismo esista gia': `btype ::= dottedid`
risolve un nome qualsiasi al tipo che quel nome vale a runtime, e i tipi composti
(`arrayType`, `dictType`, `tupleType`, `orType`, `notType`, `procType`, `funcType`) sono
oggetti del contesto come le enum. L'esempio e' gia' negli appunti del progetto
(`test_expr.txt`, `dep_types.cpl`).

## What Changes

- `type <type-expr> <nome>` al livello del modulo dichiara `<nome>` come **alias trasparente**
  del tipo: il nome vale l'oggetto tipo prodotto dalla valutazione di `<type-expr>`, senza tipo
  dichiarato. Da quel momento il nome si usa ovunque si usi un tipo.
- Forme di tipo accettate: tutte quelle di `btype` oggi (int, str, bool, float, date, time,
  datetime, any/`?`, un nome utente anche qualificato, `array[...]`, `dict[...]`, `tuple[...]`,
  tipi proc/func), piu' `not` e le unioni `a|b` del nonterminale `type`.
- L'alias e' trasparente: `int_a` si comporta esattamente come `array[int]`. Stampa il tipo
  sottostante (`? int_a` -> `array[int]`), `--typecheck` applica le stesse regole del tipo
  sottostante, `is` resta profondo sui contenitori, `int_a` e `int_b` alias dello stesso tipo
  sono indistinguibili.
- Il nome e' un nome del modulo come gli altri: si legge con `LOAD_LOCAL`/`LOAD_MODULE`, e
  dopo un `import q` si usa come tipo qualificato (`q.int_a`, `var q.int_a x`, `x is q.int_a`)
  senza copiarlo nel modulo importatore.
- Nuovo p-code `TYPEDECL` (126) con operando `<nome>`: consuma il tipo in cima allo stack e
  dichiara il nome nel contesto corrente, senza tipo dichiarato. `MAX_PCODE` passa a 126.
- Errori a runtime, come per le altre dichiarazioni: nome gia' presente
  (`name already in context`), uso prima che la dichiarazione sia stata eseguita
  (`name not found`).
- Il nome resta riassegnabile come qualunque nome di modulo: renderlo immutabile e' fuori
  perimetro.

Fuori perimetro: tipi nominali/distinti, alias parametrici/generici, tipi raffinati o
dipendenti (`type int with(this>=0) positive`, todo n. 4), alias nel corpo di una classe o di
una func/proc, controllo di tipo nel compilatore, controllo profondo dei contenitori nelle
assegnazioni (limite gia' esistente di `tipoCompatibile`, non dell'alias).

## Capabilities

### New Capabilities
- `type-alias`: dichiarazione di un alias di tipo al livello del modulo, uso del nome come
  tipo (anche qualificato tra moduli), trasparenza rispetto al tipo sottostante e p-code
  `TYPEDECL`.

### Modified Capabilities
<!-- Nessuna: l'alias produce un oggetto tipo gia' gestito da type-checking, is, qualified-access
     e local-variable-access. Le loro regole non cambiano. -->

## Impact

- `cpl2.gram`: azione di `typedecl` (emette `TYPEDECL`, dichiara il nome nello scope) e un
  helper in `parser.c`; rigenerare e committare `cpl2.c`/`cpl2.h`.
- `pcodes.h`/`pcodes.c`: `P_TYPEDECL 126`, `MAX_PCODE 126`, testo `TYPEDECL`; `asm` va
  ricostruito a mano dopo l'edit (`touch asm.c && make`).
- `interpreter.cpp`: `pcodeTypeDecl` (exec + `case` in `makePCode`). Nessuna modifica a
  `tipoCompatibile`, `tipoIs` o `adattaTipo`.
- Test: `test/type_alias.cpl` + `.out` (full), una coppia di fixture per l'uso qualificato tra
  moduli, casi d'errore in un test di sola compilazione; confronto byte per byte dei `.pcd`
  delle fixture esistenti.
- `AGENTS.md`: paragrafo sull'alias di tipo e aggiornamento dei conteggi dei p-code.
