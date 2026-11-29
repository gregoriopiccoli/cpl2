# Tasks

## 0. Base di confronto

- [x] 0.1 Copia di `interpreter` nello scratchpad; `Ir` callgrind su `fib(22)` e sul benchmark di chiamate di metodi (stesso p-code prima e dopo); 7 tempi di `fib(32)`

## 1. Posizione e stampa

- [x] 1.1 `pcodeProgram::nome` (default dal file in `loadPcd`, nome del modulo in `sys::loadModule`); `thePosizioneErrore` e `try/catch(...)` nel ciclo di `run()` che la registra al primo passaggio (D1, D2); `make` verde
- [x] 1.2 `main`: cattura, stampa `<modulo>:<riga>: <messaggio>` su stderr, `rc=1`, anche con `--bench`; prosegue verso `releaseSysObjs` e `--gc` (D3, D4); verificare con un programma che fallisce: una riga su stderr, nulla su stdout, exit 1, `--gc` senza crash
- [x] 1.3 Tolti i 10 `cout << err` prima dei `throw`; `pcodeNotImpl`/`pcodeToDo` sollevano il testo con il nome del pcode (D3); `grep` conferma che nessun `throw` è preceduto da una stampa

## 2. Verifica dei casi della spec

- [x] 2.1 A mano: errore nel programma principale, dentro una funzione, in un modulo importato, nel binding dei parametri (riga della chiamata), dopo il ritorno da una chiamata (riga del chiamante), in un default di parametro, controllo di tipo con `--typecheck` dopo un `?` (stdout con solo l'output), pcode non implementato, errore di classe bloccata; per ognuno riga e modulo corretti
- [x] 2.2 `test/errori_posizione.cpl` di sola compilazione con i casi di 2.1 commentati e le righe attese (modulo di supporto se serve un import)

## 3. Verifica complessiva e documentazione

- [x] 3.1 `make && ./runtest` verde
- [x] 3.2 `Ir` callgrind non superiori alla base di 0.1, tempi di `fib(32)` uguali entro il rumore; se crescono, applicare D5 prima di proseguire
- [x] 3.3 `AGENTS.md`: come si riportano gli errori (formato, stderr, exit 1, cattura nel `run()` più interno, niente stampe nei punti di `throw`); aggiornare le frasi "errors print on stdout"

## Workflow follow-up

- Archiviare il change (sync della nuova spec `runtime-errors` e della modifica a `class-blocked-names`) e poi committare.
