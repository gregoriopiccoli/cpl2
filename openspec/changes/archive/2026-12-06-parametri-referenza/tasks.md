# Tasks

## 1. Misura di riferimento

- [x] 1.1 `Ir` callgrind di `fib(22)` e del ciclo di chiamate di metodi posizionali, prima di toccare il codice

## 2. Pcode e compilatore

- [x] 2.1 `pcodes.h`/`pcodes.c`: `LOAD_REF_LOCAL` 129, `STORE_REF_LOCAL` 130, `PARM_REF_DEFAULT` 131, `MAX_PCODE` 131
- [x] 2.2 `cpl2.gram`: togliere `ref ::= AT ID`, aggiungere `par_expr ::= AT ID` e la forma per nome con il flag 1000000; `type AT ID` dichiara il nome con il flag per referenza; `pardeclra ::= type AT ID` + `pardecl ::= pardeclra ASSIGN expr` (emette `PARM_REF_DEFAULT`); rigenerare `cpl2.c`/`cpl2.h` (lemon exit 0, nessun conflitto)
- [x] 2.3 `parser.c`: flag per referenza nella voce di scope (`scopeDichiaraRif`), `emitAccessoNome` emette `LOAD_REF_LOCAL`/`STORE_REF_LOCAL` per un locale per referenza
- [x] 2.4 Verificare che `@x := 1`, `@x.Len()`, `var any r := @x` siano errori di sintassi e che il messaggio dei token attesi resti leggibile

## 3. Interprete

- [x] 3.1 `refObj` (contesto + posizione, tracciato) e `LOADREF` (risalita della catena, materializzazione dei campi, referenza ripassata, `@<nome>: not a variable`)
- [x] 3.2 `PARM_REF`: registrazione come `PARM` + `procParm::perRif`; `nomeProc` impostato in `makeProcOrFunc`; `calcolaLimite()` con `limite=-1` se ci sono referenze
- [x] 3.3 `PARM_REF_DEFAULT` (come `PARM_DEFAULT` + flag per referenza) e `case` in `makePCode()`
- [x] 3.4 Parametro per referenza non passato: cella privata con il default o `nil` (D8)
- [x] 3.5 Ramo lento (`initParmsVariadici` -> `initParmsLento`) e `initParmsPerNome`/`abbinaArgomenti`: controlli D4, tipi uguali, slot senza check
- [x] 3.6 `pcodeLoadRefLocal`/`pcodeStoreRefLocal` + `case` in `makePCode()`
- [x] 3.7 `firmaType` (`perRif`, stampa `T@`, sottotipo) e `procParm::print`
- [x] 3.8 Controllo del ciclo in `FOR_TO`/`FOR_DOWNTO`/`FOREACH_VAR`/`FOREACH_KEY`

## 4. Verifica

- [x] 4.1 `test/referenza.cpl`/`.out`: scenari della spec (scrittura, visibilità immediata, due risultati, contenitore, ripassata, campo d'istanza, variabile di modulo da func, per nome, promozione, stampa, `is`, metodi e func, non passato con e senza default, `@` ripassato di una cella privata)
- [x] 4.2 `test/referenza_err.cpl` (compile-only): rifiuti a runtime nei commenti, verificati a mano (con e senza `-c` per i tipi diversi)
- [x] 4.3 Errori di sintassi di `@` fuori dagli argomenti verificati a mano
- [x] 4.4 Callgrind dopo la modifica: non superiore al punto 1.1
- [x] 4.5 valgrind sulla fixture e stress test con il GC (`-g`)
- [x] 4.6 `make && ./runtest` tutto verde
- [x] 4.7 `AGENTS.md`: pcode implementati (108 -> 113 su 131), `PARM_REF`/`LOADREF` fuori dall'elenco, paragrafo sui parametri per referenza, "Adding a p-code" invariato
