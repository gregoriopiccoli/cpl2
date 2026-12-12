## 1. Cache dei moduli

- [x] 1.1 `sys::caricaModulo`: come prima istruzione, se `modules` contiene gia' `name` restituire quel modulo (prima di `jitControlla`)
- [x] 1.2 Fixture `test/import_se_stesso.cpl` + `.out`: stampa `1` e contiene `import import_se_stesso`; l'atteso e' `1` una volta

## 2. Misura e test

- [x] 2.1 Aiutante `eseguiELibera(fn)`: `runModule(fn)` e poi `theSys.unloadModules()`
- [x] 2.2 `benchPcd`: il ciclo di nanobench usa l'aiutante
- [x] 2.3 `test_cc_translation`: le esecuzioni singole (`cnt10000000`, `fib`) usano l'aiutante
- [x] 2.4 Verifica `-b`: un programma che importa un modulo che stampa mostra la stampa a ogni iterazione, e con `-g` nessun oggetto bloccato a fine processo

## 3. Verifica

- [x] 3.1 `./interpreter -t -g` (manuale, dura minuti): elenco dei bloccati vuoto, nessun oggetto di `cnt10000000`/`fib`
- [x] 3.2 `make && ./runtest`: tutti i test passano
- [x] 3.3 `AGENTS.md`: `caricaModulo` tiene il modulo in cache; `-b`/`-t` liberano i moduli dopo ogni esecuzione
