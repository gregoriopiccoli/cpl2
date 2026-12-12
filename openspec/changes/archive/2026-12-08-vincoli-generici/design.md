# Design: vincoli dei generici

## Context

Motivazione e perimetro: vedi `proposal.md`. Requisiti: `specs/generic-syntax/spec.md`.

Stato attuale di `cpl2.gram`:

```
funcname     ::= FUNC generic type ID.
procname     ::= PROC generic ID.
classname    ::= CLASS generic ID.
generic      ::= .
generic      ::= LSQ generic_list RSQ.              {emit_s(P_COMMENT,"da fare generics ...");}
generic_list ::= ID | generic_list COMMA ID.        (i nomi vengono solo liberati)

impl         ::= LT dottedid_list(N) GT.            {emit_i(P_IMPLEMENTS,N);}
classinherit ::= LPAR dottedid_list(N) RPAR.        {emit_i(P_INHERIT,N);}
dottedid     ::= ID.                                {emitLoadNome(...)}
dottedid     ::= dottedid DOT ID.                   {emit_s(P_LOADX,...)}
```

Nel p-code, `generic` viene ridotto prima di `FUNC`/`PROC`/`CLASS`: il suo `COMMENT` sta quindi
davanti alla dichiarazione, e il runtime (`pcodeNotImpl`) si ferma lì. Il lexer non ha un token
`>>` (conosce solo `>=`, `<=`, `:=`, `<>`).

## Goals / Non-Goals

**Goals:**
- Una sola regola per "tipo nominale, eventualmente con argomenti", condivisa da vincoli,
  conformità ed ereditarietà.
- Zero conflitti lemon e nessun token nuovo.
- P-code invariato per ogni sorgente che non usa le forme nuove.

**Non-Goals:**
- Decidere il p-code definitivo dei generici: il `COMMENT` è un segnaposto, che la change
  della semantica sostituirà.
- Rifiutare nel compilatore usi senza senso che la sintassi ammette (`[T, U<T>]`,
  `class mia(T)`): servono gli scope dei parametri di tipo, che arrivano con la semantica.

## Decisions

### D1. Un nonterminale `nomtipo` condiviso

```
generic_list ::= generic_par | generic_list COMMA generic_par.
generic_par  ::= ID.
generic_par  ::= ID LT nomtipo_list GT.
nomtipo_list ::= nomtipo | nomtipo_list COMMA nomtipo.     (%type int: conta N)
nomtipo      ::= dottedid.
nomtipo      ::= dottedid LSQ targ_list RSQ.               {emit_s(P_COMMENT,"da fare generics ...");}
targ_list    ::= type | targ_list COMMA type.
btype        ::= dottedid LSQ targ_list RSQ.               {emit_s(P_COMMENT,"da fare generics ...");}  (D5)
impl         ::= LT nomtipo_list(N) GT.                    (azione invariata)
classinherit ::= LPAR nomtipo_list(N) RPAR.                (azione invariata)
```

`dottedid_list` sparisce: senza usi, lemon la segnala come "can not be reduced" ed esce con 1.

"T deriva da X" (vincolo), "C è conforme a X" e "C deriva da X" sono la stessa relazione a
runtime (`classObj::derivaDa`), quindi conviene una sola sintassi e, in seguito, una sola
valutazione.

*Alternativa scartata:* un nonterminale `vincolo` che non emette niente, distinto da quello di
`impl`. Avrebbe tenuto pulito il p-code dei vincoli, ma con gli argomenti diventati `type` le loro
azioni emettono comunque (`INT_TYPE`, ...). Inoltre avrebbe duplicato la sintassi del nome
qualificato.

Lemon esce con 0 e 0 conflitti, ereditarietà compresa, e `cpl2.h` non cambia: le regole stanno
accanto a `generic`, dove `LSQ` compariva già, così lemon non rinumera i token.

### D2. Il vincolo è una lista di nomi, gli argomenti sono tipi completi

Dentro `<...>` non si ammette un `type` qualunque. `type` comprende `with lexpr`, e in
`[T<int with this>0>]` il `>` del confronto sarebbe ambiguo con quello che chiude il vincolo.
Dentro `[ ]` invece il problema non c'è: il `GT` che chiude il vincolo può arrivare solo dopo il
`RSQ`. Per questo gli argomenti sono `type` completi e `aa[int with this>0]` è sicuro. Il lexer
senza `>>` chiude `<aa[bb[int]]>` senza trucchi.

*Alternativa scartata:* vincoli come tipi qualsiasi (`T<int|float>`). Sono utili solo con una
semantica di "sottotipo" più larga di "deriva da", e costano l'ambiguità del `>`.

### D3. `targ_list` distinta da `type_list`

`type_list` accetta `type ID` ed emette `PARMNAME` (i nomi dei parametri nei tipi funzione).
Riusarla avrebbe accettato `aa[int x]`. Una lista dedicata lo rende un errore di sintassi.

### D4. Il p-code delle forme nuove: emesso, ma dietro un `COMMENT`

`nomtipo` emette come `dottedid` (`LOAD`/`LOADX`). La forma con argomenti emette anche il p-code
degli argomenti e poi un `COMMENT`. Il risultato:

```
class mia <aaa[int]>  ->  CLASS mia, INHERIT 0, LOAD aaa, INT_TYPE, COMMENT, IMPLEMENTS 1, ...
                                                                    ^ si ferma qui
proc [T<x>] p()       ->  LOAD x, COMMENT, PROC p, ...
                                  ^ si ferma qui
```

I nomi citati si leggono **prima** del `COMMENT`: un nome che non esiste ferma l'esecuzione con
`name not found` invece che con `pcode not implemented`.

Lo stack in eccesso (valori che `IMPLEMENTS N`/`INHERIT N` non si aspettano, `LOAD` del vincolo
mai consumati) non si vede mai, perché `COMMENT` lancia prima. Senza le forme nuove le azioni
sono le stesse di prima, quindi il p-code è identico.

### D5. Un generico istanziato è anche un `btype`

Durante l'implementazione è emerso che, con i soli `nomtipo`, un generico non poteva fare da
argomento di un altro: `<aa[bb[int]]>` dava errore di sintassi, perché gli argomenti sono `type` e
`type` non conosceva `nome[...]`. (La prova iniziale con lemon controllava i conflitti, non che la
forma passasse.) Si è scelto `btype ::= dottedid LSQ targ_list RSQ`: un generico istanziato è un
tipo ovunque, quindi anche dentro unioni, array e firme (`aa[bb[int]|str]`), e in `var`, parametri,
`is`, `type`. Il caso `Pila[int]()` resta fuori: lì il generico è un'espressione, e
`ref LSQ expr RSQ` è l'indicizzazione.

`nomtipo ::= dottedid LSQ ...` resta comunque, perché vincoli, conformità ed ereditarietà non
accettano un `type` qualunque (D2). Lemon non segnala conflitti tra le due regole: nei contesti di
`nomtipo` non si deriva `type`, e in quelli di `type` non si deriva `nomtipo`.

*Alternativa scartata:* un argomento dedicato (`targ ::= type | dottedid LSQ targ_list RSQ`).
Accetta `aa[bb[int]]` ma non `aa[bb[int]|str]` né `aa[array[bb[int]]]`: un tipo a metà.

## Risks / Trade-offs

- [I nomi di un vincolo dentro un metodo potrebbero finire in `usati` e quindi in `CLASSUSE`] →
  Verificato con `./asm`: non ci finiscono. Il vincolo viene ridotto prima di `scopeApri` della
  func, e il nome compila a `LOAD x`.
- [`var aa[int] x` compila ma non gira: chi lo scrive oggi lo scopre solo a runtime] → Vale già
  per `class [T]`; `AGENTS.md` elenca le forme che compilano a `COMMENT`.
- [Un vincolo risolve i nomi nello scope esterno, mentre un domani `[K<ord[K]>]` vorrà vedere `K`]
  → È materia della semantica; la sintassi lo accetta già.
- [La rigenerazione di `cpl2.c` cambia le tabelle usate da `atteso()` per le liste "expected"] →
  `runtest` (che contiene fixture di diagnostica) e lo scenario sul `'<'` atteso lo coprono.
- [Il `COMMENT` di un argomento dentro un vincolo si aggiunge a quello di `generic`] → Ce ne
  possono essere più di uno; il primo ferma comunque l'esecuzione.

## Migration Plan

Non serve: i `.pcd` esistenti non cambiano, e nessun sorgente valido prima diventa invalido
(`dottedid_list` è un sottoinsieme di `nomtipo_list`).

## Open Questions

- I vincoli F-bounded (`[K<ord[K]>]`): ammessi o vietati quando arriverà la semantica. La
  grammatica di questa change li accetta in entrambi i casi.
