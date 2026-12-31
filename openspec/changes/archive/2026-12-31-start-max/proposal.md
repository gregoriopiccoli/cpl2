## Why
Un calcolo ricorsivo che lancia thread (`fibt(n)` che fa `start fibt(n-1)`) ne creerebbe milioni. Il programma deve poter dire "un thread solo se ce ne sono pochi, altrimenti procedi come con una chiamata normale", senza scrivere contatori.

## What Changes
- `start max 8 f(x)`: se i thread vivi del programma, tranne il principale, sono meno di 8 e' uno `start` come oggi; altrimenti `f(x)` si esegue subito nel thread corrente.
- Nei due casi valgono le stesse regole: argomenti ceduti, variabili di modulo solo costanti o `shared`, il valore e' un `thread[T]` (qui gia' finito), un errore esce da `Result` o `Join`. Il risultato di un calcolo non dipende da quanti thread ci sono.
- Il numero e' un letterale o un nome (`max N`, `max cfg.quanti`). Con 0 non si creano thread.
- `max` su un generatore, e dentro `own`, e' sempre un errore.
- `start f(x)` non cambia. `max` non diventa una parola riservata: `start max(3)` lancia ancora una func di nome `max`.
- Nessuna compatibilita' da mantenere: i `.pcd` di prima non contengono la forma nuova.

## Impact
- Spec: `threads`, `contract-verifier`.
- Codice: `cpl2.gram`, `parser.c`, `pcodeinterp.h`, `turni.cpp`, `misto.c`, `verify.cpp`. Nessun pcode nuovo: `START` riceve la lettera `M`.
- Fuori da qui: `start pool`, che mette i lavori in coda; una soglia automatica sulla grandezza del lavoro.
