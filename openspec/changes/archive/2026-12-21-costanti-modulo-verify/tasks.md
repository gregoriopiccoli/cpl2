# Tasks

## 1. Cattura e lettura

- [x] 1.1 `valorePortabile` e la tabella `costModulo` (riempita in `P_CONST` dell'unità del modulo, svuotata con le altre tabelle in `riassunti()`); verifica: `VERIFY_UNITA=1` o una stampa temporanea mostra `zzz` per `c4.cpl` e niente per `const int k := f()` e per una costante di tipo `with`
- [x] 1.2 `leggiModulo`: lo slot `m:<n>` di una costante nota è `cost`, con la copia del valore e un `id` nuovo, fuori da `ingressi`; `effetti()`/`havoc()` non lo cancellano; verifica: `./verify --all c4.pcd` dà `operand proved` e `overflow refuted` con `counterexample: i = 9223372036854775708` (o un altro valore oltre `INT_MAX-100`), senza `zzz`
- [x] 1.3 `P_LOAD` in una func/proc di una costante nota non dichiarata dalla funzione, e in un metodo quando la classe ha il nome fra i `CLASSUSE`; verifica: una func dichiarata prima della costante e un metodo che legge la costante danno `proved` sugli `assert` del test

## 2. Test

- [x] 2.1 `test/verifica/costanti_modulo.cpl` + `.ver`: costante intera (il caso di `c4.cpl`), booleana, `nil`, stringa vuota con `At` (`pre of At refuted`), stringa non vuota (`pre of At` non elencato), `float`/`date` non nil (`operand`/`type of` dimostrati), costante calcolata (`not proved`), tipo `with` (come oggi), costante dopo una chiamata e dopo un ciclo, lettura per nome, metodo con e senza `CLASSUSE`; verifica: `./verify --all` coincide con il `.ver`
- [x] 2.2 Le confutazioni con ingressi in `controesempi.cpl` (+ `.out`), eseguite con `./interpreter -c --jit` con i valori del controesempio; verifica: si fermano con il messaggio dell'obbligo (`integer overflow`, `At: find cannot be empty`...)
- [x] 2.3 Confronto vecchio/nuovo `verify --all` su tutti i `.cpl` di `test/verifica/` e sulle fixture di `test/`; ogni differenza spiegata (solo `not proved` -> `proved`/`refuted`, mai il contrario), `.ver` rigenerati dopo il controllo; verifica: `./verify_test.sh` tutto passato

## 3. Documentazione

- [x] 3.1 `docs/verify in cpl2.md` (le costanti del modulo nelle funzioni, con un esempio il cui output viene da `./verify`), `verify.cpl` (la lacuna chiusa, se elencata), `AGENTS.md` (sezione `verify`, il conteggio di `verify_test.sh`); verifica: l'esempio del manuale dà l'output scritto
- [x] 3.2 `openspec validate costanti-modulo-verify --strict`; verifica: valido

## 4. Integrazione

- [x] 4.1 `make && ./runtest && ./verify_test.sh && ./repl_test.sh`; verifica: tutti passati

## Workflow follow-up

- Archiviare la change solo quando lo chiede il responsabile del progetto (`openspec archive costanti-modulo-verify --yes`), poi `openspec validate --specs --strict`.
