# Proposta: post in coda

## Why

Oggi `pre` e `post` si scrivono solo in testa al corpo di una func, proc, metodo o blocco `begin`.
Per il `pre` è naturale (vale prima che il corpo faccia qualcosa), per il `post` no: si legge
meglio dopo il codice che lo rende vero, come l'`ensure` di Eiffel in fondo alla routine. Il
compilatore sposta già i `post` in fondo al corpo, quindi scriverli lì non chiede niente al
runtime.

## What Changes

- Un `post` si può scrivere anche **in coda** al corpo di una func, proc, metodo o blocco `begin`:
  dopo l'ultima istruzione, prima dell'`end`, eventualmente seguito solo da altri `post`, righe
  vuote e commenti. Testa e coda insieme sono ammesse.
- Tutti i `post` si controllano all'uscita, nell'ordine del testo (prima quelli in testa, poi
  quelli in coda), con le regole di oggi: vedono parametri, `result`, attributi, nomi del modulo,
  `old` e le variabili del corpo con i valori finali, in testa come in coda.
- Il `pre` resta solo in testa.
- Un `post` che non è né in testa né in coda (seguito da un'altra istruzione, dentro un `if` o un
  ciclo, a livello di modulo) è l'errore di compilazione `'post' must be at the start or at the end
  of a func, proc, method or begin block` (il messaggio prima diceva solo "at the start").
- Nessun cambio nel p-code: un sorgente che compilava dà lo stesso `.pcd`; un `post` in coda
  produce lo stesso p-code dello stesso `post` scritto in testa. Interprete e `verify` invariati.

## Capabilities

### New Capabilities

Nessuna.

### Modified Capabilities

- `function-contracts`: dove si possono scrivere `pre` e `post`, e il messaggio di un `post` fuori
  posto.
- `begin-block`: il `post` del blocco anche in coda.

## Impact

- `parser.c`: `testaCorpo` (la coda: riconoscimento con la pila dei blocchi dello scanner,
  errore sul primo `post` della coda), messaggio nuovo.
- Fixture: `test/post_coda.cpl` (+ `.out`), `test/post_coda_err.cpl`, `test/verifica/post_coda.cpl`
  (+ `.ver`); commenti aggiornati in `test/contratti_err.cpl` e `test/blocco_begin_err.cpl`.
- Documentazione: `AGENTS.md` (paragrafi dei contratti e di `begin`).
