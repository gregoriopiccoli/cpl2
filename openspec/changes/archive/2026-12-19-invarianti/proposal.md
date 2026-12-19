# Proposal

## Why

`invariant` e' nella grammatica da sempre (nel corpo di una classe e come istruzione), ma compila in
un `COMMENT` che a runtime e' `pcode not implemented`. Mancano cosi' le due proprieta' "sempre vere"
che i contratti non coprono: lo stato valido di un oggetto fra una chiamata e l'altra, e cio' che un
ciclo conserva a ogni giro. Per `verify` il secondo e' il pezzo che manca di piu': oggi tutto cio' che
un ciclo scrive diventa un valore qualunque, e un `post` che dipende da un ciclo resta `not proved`
(manuale di verify, sezione 5.3). Le leggi delle funzioni astratte hanno gia' la loro parola (`law`,
change leggi-e-test): `invariant` resta il predicato che vale sempre nel suo contesto
(`purefunctions.cpl` 13.11).

## What Changes

- **Invariante di classe**: `invariant <cond> [: <msg>]` nel corpo di una classe. Vale fra una
  chiamata e l'altra e si controlla **ai confini pubblici** (decisione del proprietario, 2026-12-19):
  dopo la costruzione (inizializzatori e `Init`), all'uscita di ogni metodo chiamato dall'esterno
  dell'istanza (`o.m()`, non `m()`/`this.m()`/`inherited` da un metodo della stessa istanza), e dopo
  ogni scrittura di un attributo dall'esterno (`o.x := v`). Si eredita: una derivata rispetta anche
  gli invarianti delle basi. Fallito: `<metodo>: the invariant of line <n> of <m>.<C> is false`, o
  `<metodo>: invariant: <msg>`, sulla riga della chiamata.
- **Invariante di ciclo**: `invariant <cond> [: <msg>]` **in testa al corpo** di `while`, `for`,
  `for each`, `repeat` (dopo la riga del ciclo, prima di ogni altra istruzione; piu' d'uno ammesso).
  Vale ogni volta che si valuta la condizione del ciclo: all'ingresso e dopo ogni giro, quindi anche
  all'uscita (per `repeat`, prima di ogni `until`). Fallito: `invariant failed` / `invariant: <msg>`
  sulla riga dell'invariante.
- Altrove `invariant` e' un errore di compilazione: `'invariant' must be at the start of a loop body
  or in a class body`; dentro un `with` di classe `an invariant cannot be inside a with`.
- Le condizioni sono un contesto puro (le chiamate portano il flag `P`, come `pre`/`post`).
- **`verify`**: l'invariante di ciclo diventa un obbligo `invariant` all'ingresso del ciclo e alla
  fine di ogni giro (induzione) e un'**ipotesi** alla testa del ciclo, dopo che le variabili scritte
  sono diventate qualunque. Gli invarianti di classe: le funzioni nascoste sono unita' come le altre,
  nessun obbligo nuovo nei metodi (motivo nel design, D8).
- P-code: due pcode nuovi, `INVARIANT` (158) e `CLASS_INVARIANT` (159); nessun cambio di formato. Un
  `.pcd` vecchio con `invariant` ha il `COMMENT` e si ferma come prima.

## Capabilities

### New Capabilities

- `class-invariants`: l'invariante di classe, dove si scrive, quando si controlla, ereditarieta',
  messaggi.
- `loop-invariants`: l'invariante di ciclo, dove si scrive, quando si controlla, messaggi.

### Modified Capabilities

- `contract-verifier`: gli invarianti di ciclo come obblighi e ipotesi.

## Impact

- `cpl2.gram`, `parser.c`: la regola `invariant_stm` (con il messaggio), la testa del corpo dei cicli
  (come `testaCorpo`), lo spostamento del codice prima del test, la funzione nascosta
  `invariant.<k>` nelle classi; rigenerare `cpl2.c`/`cpl2.h`.
- `pcodes.h`/`pcodes.c`/`pcodeinterp.h`/`interpreter.cpp`: `INVARIANT`, `CLASS_INVARIANT`,
  `classObj::invarianti`, il controllo all'uscita delle chiamate di metodo, nella costruzione e nelle
  scritture esterne (un bit `FLAG_INVARIANTE` nel layout).
- `verify.cpp`: obblighi e ipotesi dei cicli; `CLASS_INVARIANT` no-op.
- Fixture: `test/invarianti.cpl` (+ errori nei `try`), `test/invarianti_err.cpl`,
  `test/verifica/invarianti.cpl`; `test/test_stm1.cpl` (solo compilazione) ha gia' un invariante di
  classe e continua a compilare.
- Manuali: `docs/classi in cpl2.md`, `docs/contratti in cpl2.md`, `docs/verify in cpl2.md`,
  `docs/leggi in cpl2.md`; `AGENTS.md`, `todo.md`; note in `purefunctions.cpl`, `typedhole.cpl`.
