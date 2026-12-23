# Proposta: verify segnala le chiamate di una func o proc astratta

## Why

Chiamare una func o proc astratta è sempre un errore a runtime (`abstract function called`, sulla riga
della dichiarazione), ma `verify` non se ne accorge: tratta un'astratta come un'unità vuota e ne
risolve la chiamata come una qualsiasi. In `pf.cpl`, `proc p() abstract` alla riga 24 e `? p()` alla
riga 26: l'interprete si ferma, `verify` non dà nessun obbligo su quella riga. Lo stesso vale per
un metodo astratto chiamato su un'istanza esatta (`A().m()`) e per un'astratta di un modulo importato
(`q.p()`). Sono errori certi, decidibili senza solver, che `verify` oggi non vede.

## What Changes

- **Nuovo obbligo `implementation of f`.** Una chiamata che `verify` risolve e il cui chiamato è
  un'astratta dà l'obbligo `implementation of f`, `refuted`, seguito da `  error: abstract function
  called` (il messaggio dell'interprete), sulla riga della chiamata. È deciso senza solver, come
  `arguments of f` e `class C`.
- **Dove:** la chiamata per nome di un'astratta del modulo (`p()`, `f(2)`), anche attraverso una
  variabile di cui `verify` sa che contiene proprio quell'astratta; un metodo astratto su un ricevente
  esatto (`var A a := A()` poi `a.m()`); un'astratta di un modulo letto (`q.p()`, `from q import p`).
- **Ordine:** gli errori di abbinamento degli argomenti (`arguments of f`) e i `type of` sui parametri
  vengono prima, come nell'interprete, che lega gli argomenti prima di eseguire `ABSTRACT`.
- **Dopo l'errore** la verifica prosegue come per gli altri errori certi: il risultato della chiamata
  è un valore qualunque del tipo del risultato (approssimato), il cammino non si chiude.

**Fuori (decisione del proprietario, 2026-12-23):** una chiamata attraverso un valore del tipo di
un'astratta di cui `verify` non conosce l'identità (`f(i)` con il parametro `t1 f`, `pf.cpl:11`) non
dà obblighi: fallisce solo se il chiamante passa l'astratta stessa, e un `not proved` su ogni chiamata
del genere sarebbe rumore. Restano fuori anche `inherited()`/`inherited.m()` verso un metodo astratto
della base e un metodo astratto chiamato su `this` o su un ricevente non esatto (una classe derivata
può ridefinirlo).

## Capabilities

### New Capabilities

### Modified Capabilities
- `contract-verifier`: un nuovo requisito, l'obbligo `implementation of f` sulle chiamate risolte di
  un'astratta.

## Impact

- `verify.cpp`: il controllo nei punti in cui una chiamata si risolve (`chiamata()`,
  `chiamataAltroModulo()`), una funzione che dice se un'unità è astratta.
- Test: `test/verifica/astratte_chiamate.cpl` + `.ver`; i casi confutati in
  `test/verifica/controesempi.cpl` (+ `.out`); `verify_test.sh` controlla che l'interprete si fermi con
  `abstract function called`.
- Manuale `docs/verify in cpl2.md` (tabella della sezione 3, sezione 5.4, sezione 8), `AGENTS.md`, la
  nota `verify.cpl` se elenca il caso.
- Nessun cambiamento all'interprete, al compilatore, al p-code.
