# Tasks

## 1. Interprete

- [x] 1.1 Misura prima: callgrind `Ir` di `fib(22)`; verifica: numero annotato qui (`fib(22)` 56.198.384; un ciclo di 1M `i = 7`: 763.080.082)
- [x] 1.2 `pcodeEq::exec` e `pcodeNe::exec`: con un operando `theNil` il risultato è il confronto dei puntatori (D1); verifica: gli scenari di "Il confronto con nil è sempre definito"
- [x] 1.3 `obj::ne` di default `not eq` (D2); verifica: lo scenario di "Il default di <> è not ="
- [x] 1.4 i messaggi di `intObj::ne/le/ge/gt` (D3); verifica: gli scenari di "I messaggi dei confronti fra int nominano l'operatore" e di "Tipi incompatibili restano un errore"
- [x] 1.5 Misura dopo; verifica: differenza annotata qui (`fib(22)` invariato, non fa `=`; il ciclo 769.080.081: +6 `Ir` per `=`. Con il controllo su entrambi gli operandi erano +8: basta il nil a destra, quello a sinistra lo risolve `nilObj::eq`)

## 2. Verificatore

- [x] 2.1 `Esec::uguale` in `verify.cpp` (D4); verifica: lo scenario "confronto con nil" e "escluso dal pre" di `contract-verifier`
- [x] 2.2 `test/verifica/operandi.cpl` (pre con `x <> nil`, nota tolta), `.ver` rigenerato e controllato, `controesempi.cpl`/`.out` senza il caso di `vuoto2`; verifica: `./verify_test.sh` exit 0

## 3. Test e documentazione

- [x] 3.1 `test/uguaglianza.cpl` + `.out`: gli scenari di `comparison-operators`, gli errori in `try` in fondo; verifica: `./runtest` la passa
- [x] 3.2 `AGENTS.md`: una riga sulla semantica di `=`/`<>` con nil e il paragrafo `=`/`<>` della sezione `verify`; verifica: letto e coerente
- [x] 3.3 `make && ./runtest`, `./repl_test.sh`, `./verify_test.sh`; verifica: exit 0

## Workflow follow-up

- Il commit lo fa l'utente.
