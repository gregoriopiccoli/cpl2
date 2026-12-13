# Tasks

## 1. Misure di partenza

- [x] 1.1 Prima di toccare il codice, compilare `fib.cpl` e un ciclo di chiamate di metodi posizionali, salvare il p-code di tutte le fixture di `test/` (per il confronto del punto 6.2) e misurare con callgrind `fib(22)` e il ciclo di metodi; annotare i numeri di `Ir`

## 2. Versione del p-code

- [x] 2.1 Aggiungere `#define PCODE_VERSIONE "0.0.2"` in `pcodes.h` e usarla in `parse()` (`emit_ver(PCODE_VERSIONE)`); verificare che `./compiler fib.cpl` scriva `#cpl20.0.2` come prima riga, anche da stdin
- [x] 2.2 In `pcodeProgram::loadPcd` confrontare con `"#cpl2" PCODE_VERSIONE` e, per una prima riga che inizia con `#cpl2` ma è diversa, scrivere `<file>: p-code version <v>, expected 0.0.2`; verificare con un `.pcd` modificato a mano a `#cpl20.0.1` sia come programma (exit 1) sia come modulo importato (`import failed`)
- [x] 2.3 In `verify.cpp` lo stesso controllo con `verify: <file>: p-code version <v>, expected 0.0.2` ed exit 2; verificare anche che un `.cpl` dia ancora `is not cpl2 p-code`

## 3. Nuovo operando di CALL

- [x] 3.1 In `cpl2.gram` sostituire la moltiplicazione per 1000000 con bit espliciti in `par_expr`/`par_list` e far emettere la chiamata da una nuova `emitCall(int)` in `parser.c` (`CALL <n>` senza flag, `CALL <n> N`/`S`/`NS` altrimenti); rigenerare `cpl2.c`/`cpl2.h` con lemon (nessun conflitto) e verificare con `./asm` che `p(1,2)`, `p(1, b:=2)`, `p(@v)`, `p(a!)`, `p(a!, b:=2)`, `array[int](1,2,3)` diano `CALL 2`, `CALL 3 N`, `CALL 1 N`, `CALL 1 S`, `CALL 3 NS`, `CALL 3`
- [x] 3.2 In `interpreter.cpp` aggiungere la lettura dell'operando (numero, spazio, lettere `N`/`S`/`V` senza ripetizioni) usata da `makePCode` per scegliere `pcodeCallRibalta`/`pcodeCallNamed`/`pcodeCall` e da `loadPcd` per segnare il file malformato; in `pcodeinterp.h` togliere `CALL_CON_NOMI`/`CALL_CON_RIBALTA`, passare `n` e flag ai costruttori e far stampare a `print()` le lettere; verificare che `CALL 2 X` e `CALL N` scritti a mano diano `<file> has errors!` e che `CALL 1 V` esegua come `CALL 1`
- [x] 3.3 In `verify.cpp` leggere i flag dall'operando (`Ins::flagCall`), usare `n+1` in `effetto()` e risolvere in `chiamata()` solo senza `N`/`S`; verificare con `VERIFY_UNITA=1` e il finto solver dello scratchpad che una chiamata posizionale sia ancora risolta e una per nome no

## 4. --jit e intestazione

- [x] 4.1 In `jit.cpp` dare a `jitPrepara` l'intestazione attesa e ricompilare quando il `.pcd` esiste, è aggiornato per data ma ha un'altra prima riga; passarla da `jitControlla`; verificare i tre scenari: programma `0.0.1` ricompilato, modulo `0.0.1` ricompilato all'`import`, `.pcd` `0.0.1` senza sorgente rifiutato senza lanciare il compilatore

## 5. Documentazione

- [x] 5.1 Aggiornare `AGENTS.md`: intestazione `#cpl20.0.2` e `PCODE_VERSIONE`, il nuovo operando di `CALL` (named parameters, spread, references), `--jit` che ricompila un p-code di un'altra versione, e la regola che da `0.0.2` in poi l'interprete deve eseguire anche le versioni precedenti; verificare con `grep -n "1000000\|2000000\|cpl20.0.1" AGENTS.md` che non resti il formato vecchio
- [x] 5.2 Aggiornare la sezione 2 di `verifica_ottimizzazioni.cpl` al formato `CALL <n> V` e segnare come risolto il problema delle soglie; verificare che il file compili ancora

## 6. Verifica d'insieme

- [x] 6.1 `make && ./runtest`: tutti i test passano
- [x] 6.2 Ricompilare le fixture e confrontare il p-code con quello salvato in 1.1: le sole differenze sono la prima riga e le `CALL` con flag
- [x] 6.3 Callgrind su `fib(22)` e sul ciclo di metodi con lo stesso programma di 1.1: stesso `Ir` per chiamata, differenze solo all'avvio
- [x] 6.4 `openspec validate formato-call --strict`
