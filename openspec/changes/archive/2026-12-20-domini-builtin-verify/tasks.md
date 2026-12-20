# Tasks

## 1. Valori

- [x] 1.1 `Val::testo` per `STR_CONST` (conservato dalle copie, perso dalle operazioni); la lunghezza degli `elementi` di un array letterale come termine; verifica: un caso nel test
- [x] 1.2 `condizioniBI(f, arg)` accanto a `testiFirme`, chiamata da `chiamataBuiltin` dopo gli obblighi `argument` (solo se l'argomento e' del tipo giusto sul cammino); verifica: compila, i test esistenti passano

## 2. Le condizioni

- [x] 2.1 Interi: `Chr`, `Left`/`Right`/`Substr`, `At`/`RAt` (`occurrence`), `MakeDate`/`MakeDateTime`/`MakeClockTime`, `math.Clamp`, `Sqrt`/`Ln`/`Log`/`Log2`/`Arcsin`/`Arccos` con argomenti interi; verifica: casi dimostrati e confutati nel test
- [x] 2.2 `overflow` di `Abs`, `Sqr`, `Gcd`, `Lcm`, `Pow`; verifica: casi nel test
- [x] 2.3 Valori non modellati: `Insert`/`Remove` di array, `dict.Remove`, `Add*` di date e datetime, stringhe (`find`, `Asc`, `Format`), `math` con float; verifica: casi `refuted` certi e `not proved` nel test
- [x] 2.4 Commenti presso i `throw` di dominio dei built-in in `interpreter.cpp`; verifica: rilettura

## 3. Test e documentazione

- [x] 3.1 `test/verifica/domini_builtin.cpl` + `.ver`, le confutazioni con ingressi in `controesempi.cpl` (fallimento con il messaggio dell'interprete); verifica: `./verify_test.sh`
- [x] 3.2 Confronto vecchio/nuovo `verify` su tutti i sorgenti: ogni `refuted` nuovo e' un errore vero; rigenerare i `.ver` cambiati dopo il controllo; verifica: `./verify_test.sh`
- [x] 3.3 `docs/verify in cpl2.md` (obblighi, 5.4, cosa non c'e'), `verify.cpl` (3.3-3.5), `AGENTS.md`, `todo.md`; verifica: gli esempi danno l'output scritto
- [x] 3.4 `make && ./runtest && ./verify_test.sh && ./repl_test.sh`; verifica: tutti passati
