# Proposta: scope di blocco

## Why

Un blocco non e' uno scope: una `var` dentro un `if`, un ciclo o un `try` dichiara il nome nel
contesto che lo contiene (il modulo o il frame) e il nome resta dopo l'`end`. Ne seguono tre difetti:

- `if ... var int x ... end` seguito da `var int x` fallisce con `name already in context` (`q.cpl`);
- un `then` e un `else` non possono dichiarare lo stesso nome;
- una `var` nel corpo di un ciclo fallisce al **secondo giro** con `name already in context`: oggi in
  un ciclo non si puo' dichiarare niente.

La correzione non deve rallentare l'esecuzione.

## What Changes

- I rami di `if`/`elseif`/`else`, i corpi di `while`, `repeat`, `for`, `for each`, i rami di `switch`
  (`case`, `else`) e i corpi di `try`, `catch`, `finally` diventano **blocchi**: una `var` dichiarata
  in un blocco e' visibile dalla dichiarazione alla fine del blocco (la condizione di `until` vede le
  variabili del corpo del `repeat`).
- Lo scope esiste **solo nel compilatore**: una variabile di blocco riceve un nome nascosto unico
  (`x.1`, `x.2`, ...: con il punto, il sorgente non lo puo' scrivere) e ogni uso di `x` nel blocco si
  compila con quel nome e con la sua posizione (`LOAD_LOCAL x.1 <pos>`). Nessun pcode in piu' sul
  percorso caldo.
- Due pcode nuovi, `BLOCK_VAR` e `BLOCK_VAR_STORE` (140, 141), dichiarano una variabile di blocco
  **ridichiarandola** se esiste gia' (il giro successivo di un ciclo): stesso costo di `VAR`/
  `VAR_STORE`; `var int x` senza valore torna `nil` a ogni giro.
- Errori di **compilazione** nuovi (contati nel codice d'uscita): una variabile di blocco con il nome
  di una gia' dichiarata nello stesso corpo (blocchi esterni, corpo della funzione o livello del
  modulo) -> `name 'x' is already declared outside this block`; due dichiarazioni dello stesso nome
  nello stesso blocco -> `name 'x' is already declared in this block`. Al livello della funzione e del
  modulo resta l'errore a runtime `name already in context`.
- **BREAKING** — la variabile di un `catch` e' una variabile del suo blocco: dopo l'`end` non esiste
  piu', e una `var e` successiva e' lecita; un `catch (T e)` con `e` gia' dichiarata fuori e' l'errore
  di compilazione sopra (prima era `name already in context` a runtime). Il nome nascosto `catch.e` e
  la sua regola spariscono.
- I messaggi a runtime che citano una variabile (check di tipo, `for`, referenze) mostrano `x`, non
  `x.1`; `Dict` esclude gia' i nomi con il punto.

## Capabilities

### New Capabilities

- `block-scope`: i blocchi delle istruzioni come scope delle variabili, nomi nascosti, ridichiarazione
  nei cicli, errori di compilazione.

### Modified Capabilities

- `exceptions`: la variabile del `catch` e' locale al ramo; cambiano "La variabile del catch" e "Il
  catch non sovrascrive una variabile non sua".

## Impact

- `parser.c`: pila dei blocchi dentro lo scope di funzione/modulo, risoluzione dei nomi
  (`emitLoadNome`/`emitStoreNome`/`emitAccessoNome`, `FOR_TO`/`FOR_NEXT`, `foreachTesta`,
  `LOADREF`), dichiarazione delle `var` di blocco, `catchApri`, errori nuovi.
- `cpl2.gram`: apertura/chiusura dei blocchi nelle azioni delle teste e delle code; `cpl2.c`/`cpl2.h`
  rigenerati.
- `pcodes.h`/`pcodes.c`: `BLOCK_VAR`, `BLOCK_VAR_STORE`, `MAX_PCODE` 141.
- `interpreter.cpp`: i due pcode, il layout dei frame (`makeProcOrFunc` li conta), `CATCH` che
  ridichiara un nome nascosto, il nome visibile nei messaggi.
- Test: un fixture nuovo `test/scope_blocco.cpl` + `.out`; `test/eccezioni.cpl`/`.out` per la nuova
  regola del `catch`; callgrind su `fib(22)` e sul ciclo di metodi.
- `AGENTS.md`: paragrafo sugli scope di blocco, la regola del `catch`, i pcode (141, implementati
  129).
