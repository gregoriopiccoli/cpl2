# Proposta: accessori get_X / set_X

## Why

Una classe che vuole controllare o calcolare un valore deve oggi esporre un metodo (`o.get_x()`,
`o.set_x(v)`), e chi la usa vede la differenza fra un campo e un valore calcolato. Con gli accessori
`o.x` e `o.x := v` restano la sintassi di un campo mentre la classe decide cosa succede, e un campo
si puo' trasformare in un valore calcolato senza cambiare chi lo usa.

## What Changes

- Su un'istanza, `o.X` / `this.X` senza un membro `X` chiama `get_X()` se la classe (o una base)
  lo ha; `o.X := v` / `this.X := v` chiama `set_X(v)`. Il valore dell'assegnamento resta `v`.
- Solo `get_X`: `X` e' in sola lettura; solo `set_X`: in sola scrittura; i due errori sono nuovi.
- A fine classe (membri ereditati compresi) nuovi errori:
  - `get_X` che non e' una func senza parametri, `set_X` che non e' una proc con un parametro;
  - un membro `X` nella stessa gerarchia di un accessore `get_X`/`set_X`;
  - `get_X` e `set_X` con tipi diversi (risultato e parametro devono coincidere).
- `get_X` e `set_X` restano metodi normali, chiamabili direttamente.
- Fuori: il nome nudo `X` nei metodi (resta la ricerca di oggi: locali, istanza, modulo),
  accessori sulla classe (`C.x`), una coppia get/set che sostituisce un campo di un'interfaccia
  `<a>`, `@o.x`.

## Capabilities

### New Capabilities

- `class-accessors`: accessori `get_X`/`set_X` di una classe, accesso `o.X`/`o.X := v`, forma e
  coerenza controllate a fine classe.

### Modified Capabilities

(nessuna: un nome che non e' ne' membro ne' accessore da' gli errori di oggi)

## Impact

- `interpreter.cpp`: `classObj` (tabella degli accessori costruita a `ENDCLASS`, controlli),
  `instanceObj::load`/`store` (ramo oggi di errore), un helper di chiamata come `instanceObj::slice`.
- Nessun p-code nuovo, nessuna modifica a grammatica, compilatore, `pcodejump[]`, cache inline.
- Fixture nuove: `test/accessori.cpl` + `.out` (con i casi d'errore a runtime in `try`),
  `test/accessori_err.cpl` (errori a fine classe, non catturabili in un `try`).
- `AGENTS.md` (Wiring, accanto ai metodi speciali), `purelexical.cpl` 1347 resta vera (interfacce
  fuori).
