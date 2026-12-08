# Design: uguaglianza con nil

## Context

Motivazione e decisioni prese con l'utente: `proposal.md`. Oggi `pcodeEq::exec` e
`pcodeNe::exec` (`interpreter.cpp`) chiamano `obj1->eq(obj2)`/`obj1->ne(obj2)`, e ogni tipo decide
da solo: `nilObj::eq` confronta col puntatore, gli altri `eq` lanciano un errore se l'operando
destro non è del loro tipo, e `obj::ne` (`cplobject.h`) è `ne not implemented`. `EQ`/`NE` non sono
in `pcodejump[]`. `pcodeCase` chiama `eq` solo con `typeid` uguali e non cambia.

## Goals / Non-Goals

**Goals:** il confronto con `nil` è sempre definito; `<>` coerente con `=`; messaggi giusti; `verify`
allineato.

**Non-Goals:** l'uguaglianza fra array, tuple, dict, istanze, funzioni e tipi non nil (resta `eq
not implemented`: identità o struttura sono un'altra decisione); confronti fra tipi incompatibili
non nil (restano errori); `< <= > >=` con nil (restano errori).

## Decisions

### D1. La regola del nil sta nei pcode

`pcodeEq::exec`: se `obj2==theNil`, il risultato è `obj1==obj2 ? theTrue : theFalse` e `eq`
non si chiama; `pcodeNe::exec` lo stesso, negato. Il nil a sinistra lo risolve già `nilObj::eq`
(e, per `<>`, il `ne` di default di D2): controllare solo l'operando destro costa 6 `Ir` invece di 8. Un solo punto, valido per ogni
tipo presente e futuro, senza toccare gli `eq` dei tipi.

*Alternativa scartata:* il controllo in ogni `eq`/`ne` (una decina di metodi, e ogni tipo nuovo
dovrebbe ricordarsene).

*Costo:* due confronti di puntatore per `EQ`/`NE`, che non sono nel percorso veloce. Si misura
con callgrind su `fib(22)` (che fa `n = 0`/`n < 2` a ogni chiamata) per conferma.

### D2. Il default di `ne` è `not eq`

`obj::ne` diventa `return eq(o)==theTrue ? theFalse : theTrue;`. Lo usano solo i valori che non
definiscono `ne`: con D1 il nil non ci arriva più, quindi oggi si vede solo dove `eq` fallisce già
(array, istanze…), con il messaggio di `eq` (`eq not implemented`). I tipi con un `ne` proprio lo
tengono, perché il loro messaggio nomina `<>`.

### D3. I messaggi degli int

In `basetypes.cpp` `intObj::ne`, `le`, `ge`, `gt` passano a `to_float` il testo con il loro
operatore (`int op <> with a non int`…). Nient'altro cambia nei messaggi.

### D4. `verify`

In `Esec::uguale` (`verify.cpp`) un operando con etichetta 0 rende il confronto definito: per `=`
il risultato è `a.tag=0 ∧ b.tag=0` se uno dei due è nil, per `<>` il contrario. L'errore resta
solo per un int o un bool a sinistra con un operando destro non nil di altro tipo (e l'opaco a
sinistra resta sconosciuto). La fixture `test/verifica/operandi.cpl` torna a `pre x <> nil and …`
(lo scenario originale della spec) e `vuoto2` non dà più obblighi; `controesempi` perde il suo
caso.

## Risks / Trade-offs

- [Un programma che contava sull'errore di `x = nil`] → Improbabile: l'errore non era
  documentato e non c'è nei test (verificato: nessun `.out` contiene `ne not implemented`).
- [`[1] <> [1]` dice `eq not implemented`] → Coerente con D2; sparirà quando si deciderà
  l'uguaglianza dei contenitori.
