# Proposta: messaggi di nil negli operatori

## Why

Un `nil` a sinistra di un operatore aritmetico o di un confronto d'ordine arriva al metodo di
default di `obj` e il programma si ferma con `ge not implemented`, `plus not implemented`,
`uminus not implemented`: sembra una funzione mancante dell'interprete, non un valore `nil` nel
programma. Succede facilmente, perché un parametro non passato vale `nil` (`p()` con `pre i>=0` in
`q.cpl`). Con il `nil` a destra il messaggio parla del tipo (`integer + with a non integer`,
`float < with a non number`) e non dice che l'operando è `nil`.

## What Changes

- `nil` a sinistra di `+ - * / div mod < <= > >=`: l'errore runtime `the left operand of <op> is
  nil`; `-nil`: `the operand of unary - is nil`.
- `nil` a destra degli stessi operatori, con a sinistra un int, un float, una str, una date, un
  datetime o un clocktime: `the right operand of <op> is nil`.
- Con un operando non `nil` del tipo sbagliato resta il messaggio di prima (`1 + true` è ancora
  `integer + with a non integer`), salvo due messaggi interni che nominano ora l'operatore scritto:
  `integer div with a non integer` (era `integer idiv ...`) e `integer mod with a non integer` (era
  `integer % ...`).
- `=` e `<>` con `nil` restano definiti; nessun altro comportamento cambia: cambiano solo i testi
  degli errori.
- Nessun cambio nel p-code, nessun pcode nuovo.

## Capabilities

### New Capabilities

Nessuna.

### Modified Capabilities

- `comparison-operators`: i messaggi di un `nil` negli operatori diversi da `=`/`<>`; il requisito
  sui messaggi dei confronti fra int vale per un operando destro non `nil`.

## Impact

- `basetypes.h`/`basetypes.cpp`: gli operatori di `nilObj`, la funzione `erroreOperando`, i due
  messaggi di `div`/`mod`, i `confronta` delle date.
- `interpreter.cpp`: il ramo d'errore di `check_num`, `check_int`, `to_float`.
- Fixture: `test/uguaglianza.cpl` (+ `.out`); messaggi aggiornati in `test/with_types.out` e
  `test/verifica/controesempi.out`.
- Documentazione: `AGENTS.md` (paragrafo di `=` e `<>` con nil).
