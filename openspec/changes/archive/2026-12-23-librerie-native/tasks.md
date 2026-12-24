## 1. Prove preliminari

- [x] 1.1 Grammatica di `native ...`; verifica: lemon esce con 0 su una copia
- [x] 1.2 `esempi/`: le tre librerie compilate e chiamate da un ospite di prova, `uso.out` con corpi cpl2 provvisori; verifica: eccezioni, `nil`, stringhe e tempi (design, Context)

## 2. Compilatore

- [x] 2.1 `cpl2.gram`, `parser.c`: `native` e `native ...` fuori dalle descrizioni, dove sono ammessi, tipi della firma; verifica: i messaggi della spec
- [x] 2.2 `NATIVE_ARGS`, `NATIVE` in `pcodes.h`/`pcodes.c`; posto nel corpo rispetto a `PURE`, `old`, `pre`, `post` e al corpo sospeso; verifica: `./asm` su func con e senza riserva, p-code dei sorgenti esistenti identico
- [x] 2.3 `--native`: `<x>_native.h` e `<x>_native.cpp`; verifica: uguali a quelli di `esempi/`, compilati con `-Wall -Wextra` senza avvisi; nomi riservati in C++; nome di modulo non valido

## 3. Interprete

- [x] 3.1 `cpl2_native.h` dalla bozza di `esempi/`; `libreria.cpp`: apertura, simbolo, versione, firme, una volta per processo; verifica: ogni casella della tabella di D7
- [x] 3.2 I due pcode: controllo degli argomenti, chiamata, risultato, errori; verifica: gli esempi, con e senza `-c`
- [x] 3.3 `--no-native`; verifica: `testo` uguale nei due modi
- [x] 3.4 Costo; verifica: callgrind su `fib(22)` e sul ciclo di metodi invariato per chiamata, costo di una chiamata `native` misurato e scritto nel manuale

## 4. verify

- [x] 4.1 `NATIVE_ARGS`, `NATIVE`, riassunti; verifica: `test/verifica/native.cpl` con il suo `.ver`

## 5. Test

- [x] 5.1 `native_test.sh`: compila gli esempi con `c++`, li esegue con le librerie, con `--no-native` e senza librerie, prova i casi di errore del caricamento; verifica: esce con 0, in meno di un minuto
- [x] 5.2 Errori di compilazione in `test/native_err.cpl`; il corpo di riserva in `test/native.cpl`, che `runtest` esegue senza librerie; verifica: `runtest`
- [x] 5.3 Tutte le suite, in parallelo: `runtest`, `verify_test.sh`, `repl_test.sh`, `nativi_test.sh`; verifica: tutte passate

## 6. Documentazione

- [x] 6.1 Guida `docs/librerie native in cpl2.md` (richiesta dall'utente), esempi in `docs/native/`, rimandi in `docs/moduli in cpl2.md` e `docs/verify in cpl2.md`; verifica: esempi eseguiti
- [x] 6.2 `AGENTS.md`: la change, `native_test.sh`, il vincolo sulle versioni dell'interfaccia, la prova a mano su Windows

## 7. Da provare

- [ ] 7.1 Windows (MinGW-w64): `libreria.cpp`, una `.dll` con `-static`, `native_test` a mano; non c'e' una macchina Windows qui
