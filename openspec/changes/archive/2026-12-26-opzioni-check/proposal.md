## Why
Oggi i controlli hanno tre regole diverse: i tipi si accendono con `-c`, i test con `-l`, i contratti sono sempre accesi e non si possono spegnere. I contratti costano: `fib(23)` con un `pre` e un `post` esegue il 54% di istruzioni in piu' (88,6 -> 136,8 milioni). Serve un'opzione per i contratti, una sola per avere tutto, e un modo per non controllare niente.

## What Changes
- `--contracts` (nuova): controlla i contratti: `pre`, `post` (anche ereditati, frecce, blocchi `begin`), `assert`, `assume`, `invariant` (cicli e classi), `state`, e lo stato dei metodi e degli attributi dentro un `with` di classe.
- `--check`, `-c`: controlla **tutto**, cioe' `--typecheck --contracts --laws`. **BREAKING**: `-c` era solo il controllo dei tipi, che resta con il nome lungo `--typecheck`.
- **BREAKING**: senza opzioni non si controlla niente: i contratti non si valutano. Vale per i sorgenti ricompilati; un `.pcd` di prima continua a controllarli.
- `--laws`/`-l` accende anche i contratti: una legge con un corpo e' fatta di `post`.

## Capabilities

### New Capabilities
- `runtime-checks`: i tre gruppi di controlli, che cosa accende ogni opzione, che cosa resta sempre.

### Modified Capabilities
- `interpreter-cli`: le opzioni.
- `assert-statement`, `assume-statement`, `inherited-contracts`, `state-statement`, `class-states`: valgono con i contratti accesi (delta da scrivere dopo la conferma del default).

## Impact
- `parser.c`, `pcodes.*` (un pcode nuovo, nessuna versione nuova), `interpreter.cpp`, `domande.c`, `traduci.c`, `misto.c`, `verify.cpp`, `runtest.c`, le suite, i manuali.
