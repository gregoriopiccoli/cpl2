## 1. Sintassi

- [x] 1.1 `cpl2.gram`: `native auto` con il corpo sotto e con `...`; `auto` riconosciuta solo dopo `native`; zero conflitti
- [x] 1.2 `parser.c`: blocchi dello scanner, testata e coda dei contratti per una firma `native auto`; stessi controlli di `native`
- [x] 1.3 Il `.pcd` di `native auto` identico a quello di `native ...` (impronta a parte); sorgenti esistenti con lo stesso p-code

## 2. Interfaccia versione 2

- [x] 2.1 `cpl2_native.h`: struttura estesa con `raise`, `CPL2_NATIVE_VERSION` 2, strutture della 1 immutate
- [x] 2.2 `interpreter.cpp`, `libreria.cpp`: accettare 1 e 2; riga e valore dell'errore
- [x] 2.3 `test/native_v1` continua a passare senza modifiche; `native_v2` con i file generati

## 3. Codice condiviso

- [x] 3.1 `cpl2_testo.h`: metodi di `str`, `At`, `RAt`, `Asc`, `Chr`, usati anche dall'interprete
- [x] 3.2 `cpl2_math.h`: le funzioni di `math`
- [x] 3.3 `cpl2_auto.h`: operazioni su `int`, valori con `nil`, errori con la riga, `fp-contract`, `#error` con `-ffast-math`
- [x] 3.4 callgrind su `fib` e sul ciclo di metodi: nessun costo per chiamata; `Makefile` aggiornato

## 4. Traduttore

- [x] 4.1 `traduci.c`: lettura del p-code, tipi della pila, unione ai salti
- [x] 4.2 Variabili, operatori, confronti (anche con `nil` e concatenati), `iif`, `and`/`or`
- [x] 4.3 `if`, `while`, `repeat`, `for`, `switch`, `switch type`, `begin`, `all`/`exists` su intervalli
- [x] 4.4 `raise`, `assert`, `assume`, invarianti, `pre`, `post`, `old`
- [x] 4.5 Chiamate fra func `native` con i contratti; costanti del modulo; metodi di `str`; `math`
- [x] 4.6 Errori `cannot translate` con riga e motivo
- [x] 4.7 Impronta del corpo nella firma e il suo messaggio

## 5. Test

- [x] 5.1 `native_test.sh`: gli esempi con e senza libreria, `errori.cpl`, l'impronta, `-Wall -Wextra` senza avvisi
- [x] 5.2 Generatore di func casuali con seme fisso: valori, messaggi e righe uguali a `-c`
- [x] 5.3 Fixture di `runtest` e di `verify_test.sh`; ASan e UBSan sul compilatore e su una libreria generata

## 6. Documenti

- [x] 6.1 `docs/librerie native in cpl2.md`: sezione su `native auto`, tabella di che cosa si traduce, sezione 15 aggiornata; esempi in `docs/native/`
- [x] 6.2 `docs/moduli in cpl2.md`, `docs/verify in cpl2.md`, `AGENTS.md`
