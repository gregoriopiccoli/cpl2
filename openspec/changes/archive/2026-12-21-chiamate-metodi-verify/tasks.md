# Tasks

## 1. Il valore metodo e la risoluzione

- [x] 1.1 `Val::metodo` (in `ugualiVal`) e il ramo di `P_LOADX` su un ricevente esatto di una classe non generica del modulo con tabella nota e `m` metodo non generico né `local`: `controllaMembro`, niente `effetti()`, il ricevente in `ric`, l'unità `<origine>.<m>`; verifica: con `VERIFY_UNITA=1` o una stampa temporanea `a.m` dà `A.m` e `b.m` (B eredita) dà `A.m`; lo scenario "variabile del modulo dopo la lettura di un metodo" è `proved`
- [x] 1.2 Il ramo di `chiamata()` per `callee.metodo` (stesse condizioni delle func: niente flag `N`/`S`, profondità, `g.ok`, numero di argomenti, niente `@`/variadici) che chiama `chiamataRisolta` con il ricevente; verifica: `pre of A.m refuted` su `a.m(0)`, `assert a.m(1) = 2` `proved` con `m` pura e il `post`, `type of x refuted` su `a.m(nil)`
- [x] 1.3 `Esec::thisLegato`, impostato sugli `Esec` di testa e coda da `chiamataRisolta`, usato da `P_THIS`; verifica: `pre this is B` confutato su `A().solo()`, non confutato su `B().solo()`

## 2. Test

- [x] 2.1 `test/verifica/chiamate_metodi.cpl` + `.ver`: gli scenari dello spec (pre, post, ereditato, ridefinito senza `pre`, diamante, argomento nil, `this`, lettura senza effetti), un ricevente parametro e uno `this.m()` in un metodo (opachi come oggi), un metodo `local` chiamato da fuori (`member` refuted, nessuna risoluzione), troppi argomenti (non risolta), una chiamata per nome (non risolta); verifica: `./verify --all` coincide con il `.ver`
- [x] 2.2 Le confutazioni con ingressi in `controesempi.cpl` (+ `.out`), eseguite con `./interpreter -c --jit`; verifica: si fermano con il messaggio dell'obbligo (`pre failed`, `x: value nil is not compatible with type int!`...)
- [x] 2.3 Confronto vecchio/nuovo `verify --all` su tutti i `.cpl` di `test/verifica/` e di `test/`; ogni differenza spiegata (solo `not proved` -> `proved`/`refuted`, obblighi nuovi `pre of C.m`/`type of` sulle chiamate risolte, mai `proved` -> altro), `.ver` rigenerati dopo il controllo; verifica: `./verify_test.sh` tutto passato

## 3. Documentazione

- [x] 3.1 `docs/verify in cpl2.md` 5.4 (le chiamate ai metodi su un ricevente esatto, con un esempio il cui output viene da `./verify`) e 8 (cosa resta: i riceventi non esatti); `verify.cpl` (5.2 e la priorità f segnate [FATTO per i riceventi esatti; RESTA: ...]); `AGENTS.md` (sezione `verify`, Calls, e il conteggio di `verify_test.sh`); verifica: l'esempio del manuale dà l'output scritto
- [x] 3.2 `openspec validate chiamate-metodi-verify --strict`; verifica: valido

## 4. Integrazione

- [x] 4.1 `make && ./runtest && ./verify_test.sh && ./repl_test.sh`; verifica: tutti passati

## Workflow follow-up

- Archiviare la change solo quando lo chiede il responsabile del progetto (`openspec archive chiamate-metodi-verify --yes`), poi `openspec validate --specs --strict`.
