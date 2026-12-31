## Why
I programmi lanciati con `os.Exec` girano gia' insieme, ma cpl2 puo' ascoltarne uno alla volta: una riga pronta a 200 ms su una pipe viene letta a 1200, quando e' finita la pipe prima (misurato). Non si puo' nemmeno tenere al massimo quattro programmi alla volta e lanciarne un altro appena uno finisce.

## What Changes
- `start f(x)` lancia una func, una proc o un metodo in un thread. Il valore e' un `thread[T]` (func) o un `thread` (proc), con `Join()`, `Result()` e `Finished()`.
- `Join(tt)` aspetta tutti i thread di un array; `JoinAny(tt)` aspetta il primo che finisce e ne da' la posizione nell'array.
- `var T x := e shared`: una variabile di modulo che i thread possono usare, solo dentro `own x ... end`, uno alla volta. `own x when c` aspetta anche che `c` sia vera.
- Le altre variabili di modulo, in un thread, sono un errore anche in lettura; costanti, func, classi e tipi no.
- Gli argomenti si **cedono**, sempre: cio' che si puo' modificare passa al thread, e chi lo usa ancora ha un errore. Chi non vuole cedere scrive `x.Clone()`, `const` o `shared`.
- `verify`: obbligo `start of f`, le variabili `shared` in `own`, la condizione di `when` come ipotesi.

I thread sono **a turno**: sono thread del sistema, ma il p-code lo esegue uno alla volta. Il turno si lascia mentre si aspetta e, ogni tanto, fra una riga e l'altra.

## Impact
- Spec nuove: `threads`, `shared-variables`, `object-handover`. Requisiti nuovi in `contract-verifier` e `os-module`.
- Pcode nuovi, nessuna versione nuova: i `.pcd` di prima girano come prima. `thread` diventa una parola riservata; `start`, `own`, `shared` e `when` sono contestuali. Nessun sorgente di `test/`, `lib/` e `docs/` usa `thread` come nome.
- Codice: `cpl2.gram`, `parser.c`, `interpreter.cpp`, un file nuovo `turni.cpp`, `sistema.cpp`, `rete.cpp`, `verify.cpp`, `traduci.c`, `misto.c`, `elaborate.cpp`, manuali.
- I calcoli scritti in cpl2 **non** vanno piu' veloci: ne gira uno alla volta. Vanno insieme i programmi esterni e le attese.
- Fuori da qui: thread su piu' core, canali, `shared` negli attributi, fermare un thread da fuori, un tempo massimo per `Join` e `when`.
