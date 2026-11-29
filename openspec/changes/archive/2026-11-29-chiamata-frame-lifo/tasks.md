# Tasks

## 1. Base di confronto

- [x] 1.1 `make && ./runtest` verde; copia del binario `interpreter`; tempi (7 esecuzioni) di `fib(32)`, benchmark a oggetti e ad accessi ripetuti (ricompilati con il compilatore attuale); profilo callgrind di `fib(22)` salvato nello scratchpad

## 2. Frame a pila

- [x] 2.1 `pilaFrame<T>` (D1) e le quattro pile al posto dei `recycler` dei frame; `mkVars()` dei quattro `procObj` diventa `prendi(...)`; `rilascia()` virtuale nei frame che svuota (D3) e restituisce alla pila; tolti `reclaim` e riciclatori dei frame (e le funzioni `show*Recycler` se non usate altrove); `make` verde
- [x] 2.2 `procObj::call` con la guardia RAII (D2) al posto di `lock`/`unlock` e del ripristino a mano; `releaseSysObjs` libera le quattro pile; `./runtest` verde e `./interpreter --gc` su `test/q2.pcd` senza frame nell'elenco degli oggetti bloccati

## 3. Parametri e risultato

- [x] 3.1 `checkTipo` inline con la parte lenta fuori linea; sonda `int` globale (rilasciata in `releaseSysObjs`); flag di adattamento per parametro in `procParm` e per il risultato in `funcObj`, calcolati in `makeProcOrFunc` (D4); `dichiaraSlot`/`store_result` li usano; verificare promozione e rifiuti invariati (`test/type_check`, `test/float`, i casi di `test/type_check_err.cpl` a mano)

## 4. Test

- [x] 4.1 `test/chiamate.cpl` + `.out`: ricorsione profonda (500), metodo -> func -> proc -> metodo con parametri e `var` propri, default che chiama una funzione con un `var`, proc e func alternate in un ciclo, promozione su parametro e risultato; output identico al binario di riferimento
- [x] 4.2 Errore dentro una chiamata annidata in un modulo importato (verifica a mano): stesso messaggio del binario di riferimento

## 5. Verifica complessiva e documentazione

- [x] 5.1 `make && ./runtest` verde; `.pcd` vecchi invariati; `--gc` senza frame bloccati alla fine
- [x] 5.2 `fib(32)`, oggetti e accessi ripetuti contro il riferimento (7 esecuzioni); nuovo profilo callgrind di `fib(22)` per confermare dove e' andato il costo; riportare i numeri
- [x] 5.3 `AGENTS.md`: frame a pila, guardia di `call`, flag di adattamento, il vincolo strutturale per le closure; aggiornare le righe sui riciclatori dei frame

## Workflow follow-up

- Archiviare il change (con sync della spec `interpreter-contexts`) e poi committare.
- Passi successivi possibili dal profilo: `run()` non ricorsivo, pila dei valori, `int` senza allocazione.
