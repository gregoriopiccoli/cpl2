# Tasks

## 1. Interprete
- [x] 1.1 Conversioni in `cpl2_testo.h` (intero e float da un testo intero, senza dipendere dalla lingua del sistema)
- [x] 1.2 `IntVal`, `FloatVal`, `Val`
- [x] 1.3 Parametro variadico nelle macro dei built-in; `Max` e `Min`
- [x] 1.4 `mod` fra `float` e misto

## 2. Descrizione e verify
- [x] 2.1 `nativi/builtin.cpl` con esempi ed errori; `nativi_test.sh` se la firma variadica lo richiede
- [x] 2.2 `testiFirme` e risultati in `verify.cpp`; `mod` nei controlli sui generi

## 3. Traduzione in C++
- [x] 3.1 `mod` fra `float`; le altre come passi dell'interprete; programmi casuali aggiornati

## 4. Prove
- [x] 4.1 `test/numeri_dal_testo.cpl`, `test/verifica/numeri_dal_testo.cpl`, casi in `controesempi.cpl`
- [x] 4.2 Conversioni confrontate con Python su migliaia di testi casuali, giusti e sbagliati
- [x] 4.3 Misure con callgrind e tutte le suite

## 5. Documentazione
- [x] 5.1 `docs/tipi in cpl2.md`, `docs/cpl2 per LLM.md` (la func `intero()` da copiare non serve piu'), `docs/moduli in cpl2.md`, `AGENTS.md`
