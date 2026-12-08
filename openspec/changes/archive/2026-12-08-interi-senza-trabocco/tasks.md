# Tasks

## 1. Riferimenti

- [x] 1.1 `make`; misurare con callgrind `fib(22)` con l'interprete attuale; verifica: numero `Ir` annotato qui (prima: `fib(22)` 56.196.819; ciclo aritmetico 538.917.871)

## 2. Interprete

- [x] 2.1 `basetypes.cpp`: `erroreTrabocco()` (noreturn, noinline, cold) e i builtin di overflow in `plus`, `minus`, `mult`; `uminus` e `quozienteIntero` danno errore su `INT64_MIN` (design D1); verifica: gli scenari di somma, sottrazione, prodotto, meno unario e i bordi
- [x] 2.2 `INT_CONST` al caricamento con `strtoll`, `errno` e fine del testo (D3); verifica: un `.pcd` scritto a mano con `INT_CONST 99999999999999999999` dà `<file> has errors!` ed esce con 1

## 3. Compilatore

- [x] 3.1 controllo dei letterali in `fact ::= INT_CONST` e `case_const` (D2), `integer constant out of range: <letterale>` contato; verifica: `? 99999999999999999999` e `var int x := 9223372036854775808` danno l'errore, `? 0 - 9223372036854775808` anche
- [x] 3.2 `-9223372036854775808` ripiegato in `INT_CONST -9223372036854775808` senza `UMINUS` (D2: pendente `intMinPos`, troncamento del buffer, controllo in `passaToken`); verifica: `./asm` mostra un solo `INT_CONST -9223372036854775808`, `case -9223372036854775808` sceglie il ramo

## 4. Test e documentazione

- [x] 4.1 `test/int_overflow.cpl` + `.out`: bordi che girano, `for` fino al massimo, `-9223372036854775808`, `case`, operazioni con un float; in coda in `try`/`catch` i casi a runtime; verifica: `./runtest` la passa
- [x] 4.2 `test/int_overflow_err.cpl` compile-only: in commento i letterali fuori intervallo (verificati a mano) e il caso non catturato `p:2: integer overflow`; verifica: compila con exit 0
- [x] 4.3 `test/int_div.cpl`/`.out`: `INT_MIN / -1` e `div -1` in `try` con `integer overflow`, `mod -1` resta `0`; `test/int64.cpl`/`.out`: i casi del giro diventano `integer overflow` in `try`; verifica: `./runtest` le passa
- [x] 4.4 ricompilare tutte le fixture e confrontare il p-code con quello di prima; verifica: cambiano solo le fixture che scrivono `-9223372036854775808` (se ce ne sono); nessuna lo scrive: identiche, tranne `int_div` e `datetime_methods` cambiate nel sorgente da `interi-64-bit`
- [x] 4.5 callgrind `fib(22)`; verifica: differenza annotata qui e in `AGENTS.md` (dopo: `fib(22)` 56.198.384, +1.565 solo all'avvio; ciclo aritmetico 539.519.748, +2 `Ir` per giro di ~7 operazioni; tempo reale uguale a HEAD alternando 9 esecuzioni)
- [x] 4.6 `AGENTS.md`: paragrafo dei float/interi (il giro a 64 bit di `interi-64-bit` e `INT_MIN` divided by `-1` diventano `integer overflow`, letterali); verifica: `grep -n "wraps" AGENTS.md` non trova più l'aritmetica intera
- [x] 4.7 `make && ./runtest` e `./repl_test.sh`; verifica: exit 0

## Workflow follow-up

- Il commit lo fa l'utente.
- Si applica dopo l'archiviazione di `interi-64-bit`.
- Archiviare dopo la revisione (`openspec archive interi-senza-trabocco`), prima di applicare `verificatore-contratti`.
