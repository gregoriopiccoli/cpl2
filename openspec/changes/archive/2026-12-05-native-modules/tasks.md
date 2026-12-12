# Tasks

## 1. Moduli nativi nell'interprete

- [x] 1.1 In `interpreter.cpp` aggiungere `bi_modulo` a livello di file, il registro dei moduli nativi (funzione con mappa `static` modulo -> elenco di nome e fabbrica) e `registraBuiltin`; `END_BUILTIN` lo usa al posto di `theBuiltIn->adx`, e `NATIVE_MODULE(nome)`/`END_NATIVE_MODULE` aprono e chiudono il namespace (design D1); verificare con `make && ./runtest` che i built-in esistenti funzionino come prima
- [x] 1.2 `cppFunc` salva il modulo e `print()` stampa `<modulo>.<nome>` (design D3); aggiornare le stampe attese in `test/at.cpl`/`.out`, `test/typecheck_builtin.cpl`/`.out`, `test/thismodule.cpl`/`.out`, `test/qualified_cache.out`, `test/nomi_bloccati.out`, `test/tm_uso.out` a `builtin.<nome>`; verificare con `./runtest` (exit 0)
- [x] 1.3 Aggiungere `nativeModuleObj` (store che rifiuta, `contestoPosizionale()` nullo) e in `sys::loadModule` la creazione dal registro prima della ricerca del file, con il GC in pausa durante le fabbriche (design D2); verificare con `./interpreter --gc` su un programma che importa `time` che non risultino oggetti persi o bloccati male

## 2. Il modulo time

- [x] 2.1 Aggiungere `BI_RIT_date` e il modulo `time` con `Date(not bool utc:=false)` e `Milliseconds()` (design D4, D5); verificare con `make` e a mano che `? time.Date()` e `? time.Date(utc:=true)` stampino le date di `date +%Y-%m-%d` e `date -u +%Y-%m-%d`, e che un ciclo di circa un secondo misuri una differenza vicina a 1000
- [x] 2.2 Nuovo test completo `test/time_mod.cpl`/`.out`: `? time`, firme di `Date` e `Milliseconds`, `? (time.Date() is date)`, `? (time.Date(utc:=true) is date)` e monotonia di due `Milliseconds()`; e un modulo `test/time_imp.cpl` (test completo con `.out` vuoto, così `runtest` lo compila prima) che importa `time`, importato dal test (`? time_imp.time` -> `<module time>`); verificare con `./runtest`
- [x] 2.3 Nuovo test di sola compilazione `test/time_mod_err.cpl` con le attese nei commenti: `time.Date := 5` (anche dopo una lettura nello stesso ciclo, per la cache in linea), `time.Date(nil)`, `Milliseconds()` senza import, doppio `import time`; verificare a mano ogni riga, una per file, confrontando stderr con il commento
- [x] 2.4 Verificare a mano la precedenza: in una directory di appoggio un `time.cpl` che stampa `caricato`, compilato in `time.pcd`, e un programma con `import time` e `? time.Date` non stampa `caricato`

## 3. Parola riservata e documentazione

- [x] 3.0 Import con nome locale già presente: correggere il commento `// first-wins` in `pcodeImport` (il codice lancia già `name already in context`) e la riga di `AGENTS.md` che dice first-wins; verificare a mano in una directory di appoggio doppio `import mm`, `var int mm := 1` + `import mm` e `import a.x` + `import b.x`, che falliscono tutti con `name already in context`

- [x] 3.1 Confermare la modifica di `parser.c` (`clocktime` al posto di `time`): `var int clocktime` è un errore di sintassi e `import time` compila; verificare con `./compiler` su due sorgenti di prova
- [x] 3.2 Aggiornare `AGENTS.md`: moduli nativi (`NATIVE_MODULE`, registro, precedenza sui file, `store` rifiutato, `contestoPosizionale()` nullo), modulo `time`, stampa `<modulo>.<nome>` dei built-in, `clocktime` al posto di `time` fra i tipi non implementati; verificare con `grep -n 'built-in>' AGENTS.md` che gli esempi usino `builtin.`

## Workflow follow-up

- Archiviare la change dopo la revisione, sincronizzando `native-modules`, `time-module`, `builtin-functions`, `this-module` e `qualified-access`.
