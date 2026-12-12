# Tasks

## 1. Riferimenti

- [x] 1.1 `make`; `sizeof(intObj)` (un programma di prova che include `basetypes.h`, o un `static_assert` temporaneo) e callgrind di `fib(22)` con l'interprete attuale; verifica: i due numeri annotati qui (prima: `sizeof(intObj)` 24, `fib(22)` 56.109.879)

## 2. Interprete

- [x] 2.1 `intObj::value` e `nuovoInt` a `int64_t`, tabella dei piccoli interi (design D1); verifica: `make` senza errori
- [x] 2.2 giro definito in `plus`/`minus`/`mult`/`uminus`/`quozienteIntero`/`restoIntero` (D2); verifica: gli scenari "oltre i 32 bit", "gli estremi" e "massimo più uno"
- [x] 2.3 `INT_CONST` con `strtoll` (D5); verifica: `var int x := 5000000000` stampa `5000000000`
- [x] 2.4 macro dei built-in a `int64_t` e controlli al confine in ogni corpo e in ogni lettura di `intObj::value` (D3), aiutandosi con `-Wconversion` temporaneo; verifica: gli scenari di "I built-in ricevono interi a 64 bit" e una compilazione senza avvisi di conversione da `int64_t` nei punti toccati
- [x] 2.5 tolti `risultatoInt` e il limite di `Size`; `time.Milliseconds()` a 64 bit (D4); verifica: lo scenario "oltre i 32 bit" di `datetime-methods`

## 3. Test e documentazione

- [x] 3.1 `test/int64.cpl` + `.out`: estremi, giro, letterali, float oltre 2^53; in coda in `try`/`catch` i casi dei built-in (`Chr`, `AddDays`, indice, e un valore oltre i 32 bit per ogni altro built-in con un parametro `int`); verifica: `./runtest` la passa
- [x] 3.2 `test/int_div.cpl`/`.out` agli estremi a 64 bit; `test/datetime_methods.cpl`/`.out`: i due casi `result out of int range` diventano stampe fuori dal `try`; verifica: `./runtest` le passa
- [x] 3.3 ricompilare tutte le fixture e confrontare il p-code; verifica: `.pcd` identici (il compilatore non cambia), tranne `int_div` e `datetime_methods` di cui e' cambiato il sorgente
- [x] 3.4 `sizeof(intObj)` e callgrind `fib(22)` dopo; verifica: differenze annotate qui e in `AGENTS.md` (dopo: `sizeof(intObj)` 24, invariato; `fib(22)` 56.196.819, +0,15%; ciclo aritmetico 537.717.005 -> 538.917.871, +0,22%; tempo reale uguale)
- [x] 3.5 `AGENTS.md`: `int` a 64 bit, `nuovoInt(int64_t)`, giro provvisorio, built-in (`time.Milliseconds`, `SecondsTo`, `Size` senza limite), `-1..20` invariato; verifica: `grep -n "24.8\|32-bit\|out of int range" AGENTS.md` non trova più frasi superate
- [x] 3.6 `make && ./runtest` e `./repl_test.sh`; verifica: exit 0

## Workflow follow-up

- Il commit lo fa l'utente.
- Archiviare (`openspec archive interi-64-bit`) prima di applicare `interi-senza-trabocco`.
