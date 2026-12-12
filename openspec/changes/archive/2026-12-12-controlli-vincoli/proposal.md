# Proposal

## Why

I vincoli dei parametri di tipo (`[T<sortable>]`) funzionano sui casi normali, ma una verifica ha
trovato vincoli accettati alla dichiarazione e mai soddisfacibili, e ridefinizioni di metodi generici
che restringono i vincoli della base senza nessun errore:

- un template come vincolo (`[T<pila>]`) rifiuta ogni argomento, anche `pila[int]`;
- un vincolo che non è un tipo (`[T<k>]` con `k` = 3) fallisce solo all'istanziazione, con il
  messaggio `does not satisfy the constraint 3 of T`;
- un tipo `with` come vincolo non è mai soddisfatto (fra tipi un `with` vale solo per identità);
- con `class A` / `proc [U<s>] p()` e `class B(A)` / `proc [U<s2>] p()`, `var A x := B()` poi
  `x.p[s]()` fallisce, anche se rispetta il vincolo di `A`.

## What Changes

- **Controlli alla dichiarazione** di classi, func, proc e metodi generici (`GENERIC_CLASS`,
  `GENERIC_FUNC`), prima che il nome sia dichiarato. Un vincolo, anche come alternativa di
  un'unione o dentro un `T!`:
  - che è un template: `class m.pila is generic: give its type arguments`;
  - che non è un tipo: `proc m.f: 3 is not a type`;
  - che è un tipo `with`: `proc m.f: a with type cannot be a constraint`.
- **Ridefinizioni dei metodi generici**, alla fine della classe (`ENDCLASS`), rispetto alla versione
  di ciascuna base diretta:
  - stesso numero di parametri di tipo: `class m.B: p takes 1 type parameters in m.A but 2 in m.B`;
  - vincoli uguali o più larghi: ogni vincolo della derivata deve essere un supertipo di almeno un
    vincolo della base; altrimenti `class m.B: the constraint m.s2 of U in p is narrower than in m.A`.
- **Invariato:** l'istanziazione e i suoi messaggi; `inherited(x)` con un argomento accettato solo
  dalla derivata resta l'errore a runtime del vincolo della base (documentato); il p-code; le
  chiamate.

## Capabilities

### New Capabilities
(nessuna)

### Modified Capabilities
- `generic-classes`: un requisito nuovo sui vincoli controllati alla dichiarazione.
- `generic-functions`: lo stesso requisito per func, proc e metodi.
- `generic-methods`: un requisito nuovo sui vincoli e sul numero di parametri di tipo nelle
  ridefinizioni.

## Impact

- `interpreter.cpp`: un controllo comune dei vincoli chiamato da `pcodeGenericClass::exec` e
  `pcodeGenericFunc::exec`; `classObj::expandBaseClasses` confronta i template ridefiniti.
- Nessuna modifica a compilatore, grammatica, p-code, `verify`.
- Test: casi nuovi in `test/classi_generiche.cpl`, `test/funzioni_generiche.cpl`,
  `test/metodi_generici.cpl` (dentro `try` solo quelli che un `try` può prendere: le dichiarazioni
  non stanno in un `try`, quindi soprattutto nei fixture `_err` compile-only, verificati a mano).
- Documentazione: `docs/generici in cpl2.md`, `AGENTS.md`.
