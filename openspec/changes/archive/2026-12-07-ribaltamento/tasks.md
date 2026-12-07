# Tasks

## 1. P-code e grammatica

- [x] 1.1 `pcodes.h`: `#define P_RIBALTA 137`, `MAX_PCODE 137`; `pcodes.c`: `pcodetxt[P_RIBALTA]="RIBALTA"`
- [x] 1.2 `cpl2.gram`: `par_expr(N) ::= lexpr NOT.` (emette `RIBALTA`, `N=3000001`); `par_list` combina i flag a bit (`(fP|fQ)*1000000 + cP+cQ`); commenti
- [x] 1.3 Rigenerare `cpl2.c`/`cpl2.h` con `lemon` (nessun conflitto), `make`
- [x] 1.4 Verificare che i `.pcd` di tutte le fixture senza `!` siano identici a prima (compilare con il vecchio e il nuovo `compiler`, `cmp`)

## 2. Interprete

- [x] 2.1 `ribaltaObj` (marcatore con il valore, tracciato) e `pcodeRibalta` (`case P_RIBALTA` in `makePCode`)
- [x] 2.2 `makePCode`: `CALL` con operando >= 2000000 -> `pcodeCallRibalta` (codice interno 251, stampa `CALL <operando>`), prima del controllo `CALL_CON_NOMI`
- [x] 2.3 `pcodeCallRibalta::exec` fuori linea: espansione in fondo alla pila (array/tupla -> elementi, dict -> `nomeParmObj` + valore, altro -> `ribaltamento: <v> non e' un array, una tupla o un dict`), spostamento del blocco, `callPerNome(n')` se ci sono nomi o referenze, altrimenti `call(n')`
- [x] 2.4 callgrind: `fib(22)` e un ciclo di chiamate per nome con lo stesso p-code di prima: nessuna istruzione in piu'

## 3. Test

- [x] 3.1 `test/ribaltamento.cpl` + `.out`: array, tupla, espressione (`f()!`), contenitore vuoto, dict, array+dict, piu' ribaltamenti dello stesso tipo, insieme a `x:=` e `@v`, variadici `...` e `*`, metodo di classe, metodo built-in (`"pippo".Left([2]!)`), built-in per nome (`At({...}!)`), `C([5]!)` con `Init`, `V([]!)` senza `Init`; errori in `try`: `3!`, `nil!`, `passed twice`, `too many parameters`, `not found`
- [x] 3.2 Sintassi: `array[int]([1]!)` resta un errore di sintassi (verificato a mano)
- [x] 3.3 `make && ./runtest` tutto verde; `./asm` mostra `RIBALTA` (asm ricompilato con `pcodes.h`)

## 4. Documentazione

- [x] 4.1 `AGENTS.md`: paragrafo sul ribaltamento (grammatica, flag a bit dell'operando di `CALL`, `RIBALTA`, `pcodeCallRibalta`, ritorno al percorso posizionale), conteggio dei pcode (`Don't assume a construct runs`: 137 definiti)
- [x] 4.2 `todo.md`: ribaltamento nei costruttori tipizzati, se servira'
