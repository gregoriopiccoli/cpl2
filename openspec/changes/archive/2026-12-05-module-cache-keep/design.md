## Context

`sys::loadModule` (gli `import`) guarda la cache prima di caricare; `sys::caricaModulo`, chiamato
direttamente da `runModule` per il programma principale, no: scrive `modules[name]=ctx` anche se
il nome c'e' gia'. Il modulo sostituito e' bloccato (`ctx->lock()`) e possiede il suo
`pcodeProgram` (non GC), che solo `moduleObj::release()` sblocca e cancella. Con `-t`,
`runModule(x)` seguito da `benchPcd(x)` lascia cosi' un modulo orfano per programma.

## Goals / Non-Goals

**Goals:** nessun modulo sovrascritto in cache; `-b` e `-t` senza moduli che sopravvivono a
un'esecuzione; `-t` che termina senza oggetti bloccati.

**Non-Goals:** cambiare la semantica degli `import`, la cache con `--jit` (`theJitVerificati`
resta per processo), i test C++ di `-t` (`test_cc`, `test_fib_cc`), che non usano `theSys`.

## Decisions

- **Tenere il modulo esistente, non ricaricarlo.** In `caricaModulo` il controllo della cache e'
  la prima istruzione, prima di `jitControlla`: un modulo gia' caricato non costa ne' `stat` ne'
  compilazione. Alternativa scartata: rilasciare il vecchio e ricaricare (rieseguirebbe un
  modulo che un altro modulo sta magari ancora usando, e contraddice la regola degli `import`).
- **Conseguenza:** senza scaricare, un secondo `runModule` dello stesso file non eseguirebbe
  niente, e la prima iterazione della misura di `-t` misurerebbe un programma che non gira. Per
  questo lo scaricamento dopo ogni esecuzione e' obbligatorio, non solo ordine.
- **Un aiutante solo.** `eseguiELibera(fn)` = `runModule(fn)` + `theSys.unloadModules()`, usato
  nel ciclo di `benchPcd` e per le esecuzioni singole di `test_cc_translation`; la regola sta in
  un punto. `unloadModules()` libera tutta la cache, quindi anche moduli importati e nativi.
- **Eccezioni.** Se un'esecuzione solleva, l'eccezione esce da nanobench fino a `main`, dove
  `releaseSysObjs` libera tutto: l'aiutante non ha bisogno di un `try`.

## Risks / Trade-offs

- [Un programma principale con lo stesso nome di un modulo gia' in cache non verrebbe eseguito]
  -> in un'esecuzione normale la cache e' vuota quando parte il programma principale; con `-b`/`-t`
  lo e' grazie allo scaricamento. Resta il caso gia' noto `time.pcd` (cache vuota: il programma
  viene eseguito e messo in cache come `time`).
- [La verifica di `-t` dura minuti] -> una sola esecuzione manuale `./interpreter -t -g`; il
  comportamento della cache si verifica anche con una fixture di `runtest`.
