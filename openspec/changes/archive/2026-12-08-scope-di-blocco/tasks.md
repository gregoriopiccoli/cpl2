# Tasks

## 1. Pcode

- [x] 1.1 `pcodes.h`/`pcodes.c`: `P_BLOCK_VAR` 140, `P_BLOCK_VAR_STORE` 141, `MAX_PCODE` 141
- [x] 1.2 `interpreter.cpp`: `pcodeBlockVar`/`pcodeBlockVarStore` (dichiarano o ridichiarano), `case` in `makePCode()`, conteggio in `makeProcOrFunc`
- [x] 1.3 `CATCH`: un nome con il punto si ridichiara; `catch.e` solo per il p-code vecchio; `makeProcOrFunc` non aggiunge `catch.e` per un nome nascosto
- [x] 1.4 `nomeVisibile(intern)` e il suo uso nei messaggi che citano una variabile (check di tipo, `for`, `for each`, `LOADREF`, referenze)

## 2. Compilatore

- [x] 2.1 `parser.c`: pila dei blocchi nello scope di funzione/modulo, `bloccoApri`/`bloccoChiudi`, contatore dei nomi nascosti
- [x] 2.2 risoluzione dei nomi attraverso i blocchi aperti in `emitLoadNome`/`emitStoreNome`/`emitAccessoNome`, `FOR_TO`/`FOR_DOWNTO`/`FOR_NEXT`, `foreachTesta`, `LOADREF`
- [x] 2.3 dichiarazione in un blocco: `BLOCK_VAR`/`BLOCK_VAR_STORE` con il nome nascosto, errori `name 'x' is already declared in this block` / `outside this block`
- [x] 2.4 `catchApri`: la variabile del catch come variabile del blocco, niente piu' `catch.e`
- [x] 2.5 `cpl2.gram`: apertura e chiusura dei blocchi nelle azioni (D3); rigenerare `cpl2.c`/`cpl2.h` (nessun conflitto)
- [x] 2.6 `./asm` mostra `BLOCK_VAR`/`BLOCK_VAR_STORE` (da `pcodetxt`, `make` ricompila `asm`)

## 3. Test

- [x] 3.1 `test/scope_blocco.cpl` + `.out`: il caso di `q.cpl`, stesso nome in `then`/`else`, `var` in `while`/`for`/`for each`/`repeat` (con `until` che la legge), `var` senza valore che torna `nil` a ogni giro, blocchi annidati, `switch`, `try`/`catch`/`finally`, dentro una proc e al livello del modulo, variabile di blocco come variabile di un `for`, passata per referenza, in una comprehension, `Dict` del modulo che non la mostra, messaggio del check di tipo con il nome visibile (in `try`)
- [x] 3.2 file compile-only o prove a mano per gli errori di compilazione (shadowing, doppia dichiarazione nello stesso blocco, `catch (T e)` con `e` gia' dichiarata)
- [x] 3.3 `test/eccezioni.cpl`/`.out` e gli altri fixture toccati dalla regola nuova del `catch`
- [x] 3.4 `make && ./runtest`, `./repl_test.sh`
- [x] 3.5 callgrind: `Ir` di `fib(22)` e del ciclo di metodi invariati

## 4. Documentazione

- [x] 4.1 `AGENTS.md`: scope di blocco, regola del `catch`, pcode 141 (implementati 129)
