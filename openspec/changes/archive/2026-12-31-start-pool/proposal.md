## Why
Chi ha tanti lavori da fare (cento file da comprimere, mille righe da calcolare) vuole scriverli tutti con uno `start` ciascuno e farne girare pochi per volta. Oggi deve scrivere da se' un canale e un gruppo di thread che ne prendono i lavori. `start max` non basta: quando i posti sono finiti chi lancia esegue il lavoro lui stesso, e intanto non va avanti.

## What Changes
- `start pool 4 f(x)`: il lavoro va in coda e chi lancia prosegue sempre. Il pool ne esegue al massimo 4 per volta, nell'ordine in cui sono arrivati.
- Il valore e' un `thread[T]`, come per ogni `start`. `Finished()` e' `false` finche' il lavoro e' in coda. `Result()` e `Join()` su un lavoro ancora in coda lo eseguono subito, nel thread che lo chiede.
- Il pool e' uno per programma. Chi calcola o aspetta qualcosa da fuori (una pipe, un socket, `time.Sleep`) occupa un posto; chi aspetta un altro thread, un canale o un `own` lo lascia.
- Le regole sono quelle di `start`: argomenti ceduti alla riga dello `start`, variabili di modulo costanti o `shared`, errori degli argomenti e dei `pre` dallo `start`, quelli del corpo da `Result` o `Join`.
- `pool` su un generatore e' un errore. `pool` non diventa una parola riservata: `start pool(3)` lancia ancora una func di nome `pool`.
- `start f(x)` e `start max n f(x)` non cambiano.
- Nessuna compatibilita' da mantenere: i `.pcd` di prima non contengono la forma nuova.

## Impact
- Spec: `threads`, `contract-verifier`.
- Codice: `cpl2.gram`, `parser.c`, `pcodeinterp.h`, `interpreter.cpp`, `turni.cpp`, `misto.c`, `verify.cpp`. Nessun pcode nuovo: `START` riceve la lettera `C` (coda).
- Fuori da qui: i generatori nel pool, piu' pool con un nome, le priorita', togliere un lavoro dalla coda, un limite alla lunghezza della coda.
