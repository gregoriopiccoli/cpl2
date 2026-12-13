# Proposal

## Why

L'operando del pcode `CALL` codifica in un solo intero sia il numero di elementi sulla pila sia i
flag, come `flags*1000000 + n` (1 = nomi o referenze, 2 = spread). La scelta era nata quando ogni
pcode aveva un solo valore; oggi molti pcode ne hanno più d'uno (`LOAD_LOCAL x 3`,
`CATCH "e.1 L5"`, `LOAD_INHERITED "C m 0"`). L'intero è diventato la parte più oscura del
formato, ed è anche fragile: `makePCode` riconosce i flag con delle soglie, quindi un flag nuovo
(quello della chiamata verificata di `verifica_ottimizzazioni.cpl`, sezione 2) verrebbe preso
per uno spread. Conviene cambiarlo ora, mentre cpl2 non è pubblicato e nessun `.pcd` esterno va
conservato.

## What Changes

- **BREAKING** L'operando di `CALL` diventa `<n>` seguito, se servono, da uno spazio e da lettere
  di flag: `N` (nomi o referenze), `S` (spread), `V` (chiamata verificata, riservata: il formato
  la prevede ma per ora si esegue come una chiamata normale). Esempi: `CALL 3`, `CALL 3 N`,
  `CALL 3 NS`. Una chiamata senza flag ha lo stesso p-code di oggi.
- Il compilatore emette il nuovo formato. I costruttori tipizzati (`array[int](...)`,
  `dict[int](...)`) emettono già una `CALL` senza flag, quindi non cambiano.
- L'interprete analizza l'operando una volta, al caricamento, e sceglie la classe del pcode con
  test sui flag invece delle soglie: nessun costo nuovo a runtime. Un operando malformato o con
  una lettera sconosciuta è un p-code con errori (`<file> has errors!`).
- `verify` legge il nuovo operando: numero di argomenti e flag.
- **BREAKING** La versione del p-code passa da `0.0.1` a `0.0.2` (intestazione `#cpl20.0.2`). La
  versione è scritta una volta sola, in `pcodes.h`, e la usano compilatore, interprete e
  `verify`.
- Un `.pcd` con l'intestazione di un'altra versione non si esegue: l'interprete e `verify` lo
  dicono con un messaggio che nomina le due versioni. Per questa volta l'interprete non esegue le
  versioni precedenti.
- Con `--jit`, un `.pcd` di un'altra versione si ricompila quando esiste il sorgente
  corrispondente, come un `.pcd` mancante o più vecchio del sorgente.
- Da qui in avanti vale una regola di progetto: l'interprete deve saper eseguire anche il
  p-code delle versioni precedenti. La regola si scrive in `AGENTS.md`; non si implementa ora,
  perché `0.0.1` è l'unica versione precedente e cpl2 non è pubblicato.

## Capabilities

### New Capabilities
- `pcode-format`: il formato del file `.pcd`: l'intestazione con la versione, cosa succede con
  una versione diversa, e la forma dell'operando di `CALL` con i suoi flag.

### Modified Capabilities
- `jit-compilation`: con `--jit` un p-code di un'altra versione si ricompila dal sorgente, come
  un p-code mancante o più vecchio.

## Impact

- `pcodes.h`: la versione del p-code come costante condivisa.
- `cpl2.gram` (`par_list`, `par_expr`, `ref ::= ref LPAR par_list RPAR`): i flag diventano
  lettere; `cpl2.c`/`cpl2.h` rigenerati.
- `parser.c`: `emit_ver` con la costante.
- `interpreter.cpp` (`makePCode`, `loadPcd`), `pcodeinterp.h` (`pcodeCall`, `pcodeCallNamed`,
  `pcodeCallRibalta`, le costanti `CALL_CON_NOMI`/`CALL_CON_RIBALTA`).
- `jit.cpp` (`jitPrepara`): legge l'intestazione del `.pcd`.
- `verify.cpp`: controllo dell'intestazione e lettura dell'operando di `CALL`.
- `asm.c`: nessuna modifica (stampa l'intestazione e gli operandi come sono).
- `AGENTS.md`: formato di `CALL`, versione `#cpl20.0.2`, regola sulle versioni precedenti.
- Tutti i `.pcd` vanno ricompilati; `runtest` e `--jit` lo fanno da soli.
