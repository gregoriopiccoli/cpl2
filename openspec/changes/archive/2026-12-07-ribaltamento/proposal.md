# Proposta: ribaltamento di array e dict negli argomenti di una chiamata

## Why

Un programma che ha gli argomenti gia' raccolti in un array o in un dict oggi non puo' passarli a
una proc/func/metodo senza scriverli uno per uno. Un vecchio programma da portare usa la forma
`p(a!)`: con `a` array diventa `p(1,2,3)`, con `d` dict diventa `p(a:=10, b:=200)`. Serve per
compatibilita' ed e' il naturale complemento dei variadici `T a ...` e `T d*`, che fanno
l'operazione inversa nella dichiarazione.

## What Changes

- Nuova forma di argomento `x!`, su qualsiasi espressione (`p(a!)`, `p((x)!)`, `p([1,2]!)`,
  `p(f()!)`): a runtime un array o una tupla diventano i loro elementi come argomenti posizionali,
  un dict diventa un argomento per nome `chiave := valore` per ogni voce.
- Una chiamata puo' avere quanti `!` vuole, mescolati ad argomenti normali, per nome e `@v`;
  l'espansione avviene nell'ordine scritto, poi valgono le regole attuali dei parametri per nome
  (`passed twice`, `not found`, `too many parameters`, default, variadici).
- Vale per proc, func, metodi, metodi built-in, built-in e costruzione `C(...)`.
- `x!` su un valore che non e' un array, una tupla o un dict (anche `nil`) e' un errore a runtime:
  `ribaltamento: <valore> non e' un array, una tupla o un dict`.
- Le chiamate senza `!` non cambiano ne' p-code ne' costo.
- Fuori: `!` fuori dagli argomenti di una chiamata, nei costruttori tipizzati
  (`array[int](a!)` resta un errore di sintassi), ribaltamento per referenza.

## Capabilities

### New Capabilities

- `argument-spread`: il ribaltamento `x!` di array, tuple e dict negli argomenti di una chiamata.

### Modified Capabilities

(nessuna: i requisiti dei parametri per nome restano veri, il ribaltamento li riusa)

## Impact

- `cpl2.gram`: `par_expr ::= lexpr NOT` (verificato con lemon: nessun conflitto), il flag del
  ribaltamento nell'operando di `CALL`; rigenerare `cpl2.c`/`cpl2.h`.
- `pcodes.h`/`pcodes.c`: p-code `RIBALTA` (137, `MAX_PCODE` 137).
- `interpreter.cpp`: `pcodeRibalta` (marcatore), una variante interna della chiamata che espande i
  marcatori sulla pila e poi chiama.
- `parser.c`: riga di `testiToken[]` invariata (nessun token nuovo).
- Fixture nuove `test/ribaltamento.cpl` + `.out`; `AGENTS.md`.
