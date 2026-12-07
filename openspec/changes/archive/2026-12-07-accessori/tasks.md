# Tasks

## 1. Classe

- [x] 1.1 `interpreter.cpp`: `classObj::accessori` (intern di `X` -> `{posGet, posSet}`) e `checkAccessori()`: prefissi `get_`/`set_` con resto non vuoto sui nomi del layout (propri ed ereditati), forma (func senza parametri / proc con un parametro non variadico e non `@`), conflitto con un membro `X`, tipi uguali (`sottotipo` nei due sensi sulle firme); messaggi come nella spec
- [x] 1.2 `pcodeEndClass`: chiamare `checkAccessori()` dopo `checkMetodiSpeciali()`

## 2. Accesso

- [x] 2.1 `instanceObj::load`: se `loadDirect` fallisce, una funzione `noinline` prova la tabella: `posGet` -> chiamata di `get_X` (come `instanceObj::slice`), solo `posSet` -> `X e' in sola scrittura`, altrimenti l'errore di oggi
- [x] 2.2 `instanceObj::store`: se `storeDirect` fallisce, `posSet` -> chiamata di `set_X(v)` scartando il `nil`, solo `posGet` -> `X e' in sola lettura`, altrimenti l'errore di oggi
- [x] 2.3 Controllare con callgrind che `fib(22)` e un ciclo di chiamate di metodo e accessi a campi abbiano lo stesso `Ir` di prima

## 3. Test

- [x] 3.1 `test/accessori.cpl` + `.out`: getter calcolato, setter con getter, `this.X`, accessore ereditato e ridefinito, promozione nel setter, chiamata diretta `get_x()`, valore dell'assegnamento `? (c.x := 4)` se esprimibile, sola lettura/scrittura e tipo rifiutato e nome nudo in fondo in blocchi `try`/`catch` con riga e messaggio
- [x] 3.2 `test/accessori_err.cpl` (sola compilazione): i casi di fine classe nei commenti (forma, conflitto campo/accessore anche nella derivata, tipi diversi anche con setter nella derivata, `var int get_x`), uno lasciato attivo con stderr e uscita 1 attesi, verificati a mano
- [x] 3.3 `make && ./runtest` tutto verde

## 4. Documentazione

- [x] 4.1 `AGENTS.md`: paragrafo "Accessors" in Wiring accanto ai metodi speciali (tabella a `ENDCLASS`, ramo di errore di `load`/`store`, niente nome nudo, cache inline non usata)
- [x] 4.2 `todo.md`: accessori sul nome nudo nei metodi e coppie get/set che soddisfano un campo di un'interfaccia `<a>` (purelexical.cpl 1347)
