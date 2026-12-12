# Tasks

## 1. Riferimenti prima della change

- [x] 1.1 `make`; compilare ogni `test/*.cpl` in una directory temporanea e conservare i `.pcd` come riferimento; misurare con callgrind `Ir` di `fib(22)` e di un ciclo di chiamate di metodo, annotando i numeri; verifica: un `.pcd` per sorgente e due numeri `Ir` annotati (riferimento: `fib(22)` 56.169.434 Ir, ciclo metodi 100000 giri 211.145.192 Ir)

## 2. Interprete

- [x] 2.1 `layout`: `vector<char> costante` parallelo a `nomi` (cresce in `aggiungi`, copiato con il layout); `contextObj::costanteSlot(pos)` e `marcaCostante(pos)`; verifica: compila, `runtest` invariato
- [x] 2.2 `pcodeConst` (pcode 80, operando = nome internato): marca la posizione del nome nel contesto corrente, `name not found` se non è dichiarato; `case P_CONST` in `makePCode()`, fuori da `pcodejump[]`; verifica: un `.pcd` con `VAR_STORE k`, `CONST k` gira
- [x] 2.3 `erroreCostante(intern)` `noinline`/`cold` (`<nome>: a constant cannot be assigned`, con `nomeVisibile`); controllo in `contextObj::store(intern)` e sul colpo di cache di `pcodeStoreX`; `storeSlot` invariato; verifica: `q.k := 2` e il caso `m.k` stessa riga/moduli diversi falliscono
- [x] 2.4 `pcodeLoadRef`: slot costante -> `@<nome>: a constant cannot be passed by reference`; `pcodeFrom`: copia il bit; `BLOCK_VAR_STORE` ridichiara anche uno slot costante; verifica: scenari di `from` e del ciclo della spec

## 3. Compilatore

- [x] 3.1 `cpl2.gram`: `vardecl ::= const_apri type var_list local`, `const_apri ::= CONST`, via il nonterminale `const`; rigenerare `cpl2.c`/`cpl2.h`; verifica: lemon esce con 0, nessun conflitto, `var int k := 10 const` è un errore di sintassi e `const int k := 10` compila
- [x] 3.2 `parser.c`: attributo "costante" nei nomi dello scope; `constApri` accende il flag (errore `const is not allowed in a class body` in uno scope di classe), la riduzione di `vardecl` lo spegne; `varInitChiudi` emette `CONST <nome risolto>` dopo `VAR_STORE`/`BLOCK_VAR_STORE`; `varSenzaValore` con il flag: `constant 'k' needs a value`; verifica: `./asm` di `const int a := 1, b := 2` mostra `VAR_STORE a`, `CONST a`, ..., `CONST b`; in un blocco `CONST x.<n>`
- [x] 3.3 errori di assegnazione (design D5): `emitStoreNome`, `for_init`, `foreachTesta`, `par_expr ::= AT ID`, `thismodule.k :=`; verifica: ogni scenario di compilazione della spec dà il messaggio alla posizione giusta e il codice d'uscita conta l'errore
- [x] 3.4 nomi di `from` marcati "esterni" nello scope: `emitStoreNome` emette `STORE` per nome (design D6); verifica: `./asm` di `from m import j` + `j := 2` mostra `STORE j`; il p-code delle fixture che non assegnano nomi di `from` è identico al riferimento di 1.1

## 4. Test e documentazione

- [x] 4.1 `test/costanti.cpl` + `.out` (con `test/costanti_mod.cpl`, `test/costanti_mod2.cpl` moduli con `.out` vuoto): dichiarazione, promozione, proc, metodo, array costante modificato, `const` nel ciclo, `from` non costante; in coda, sotto `-- errori a runtime`, in `try`/`catch` con `err.Line()` e `err.Message()`: `q.k :=`, `m.k` stessa riga, uso prima della dichiarazione, `from` costante, `@` raggiunto a runtime se possibile; verifica: `./runtest` la passa
- [x] 4.2 `test/costanti_err.cpl` compile-only: in commento ogni errore di compilazione della spec con il messaggio atteso, verificato a mano, e un caso non catturato con la riga di stderr e l'exit 1; verifica: compila con exit 0 e i casi a mano danno i messaggi annotati
- [x] 4.3 `repl_test.sh`: caso `const int k := 1` / `k := 2` / `? k`; verifica: `./repl_test.sh` passa
- [x] 4.4 ricompilare tutte le fixture e confrontare con il riferimento di 1.1; verifica: `.pcd` identici, salvo quelli con assegnazioni a nomi di `from` (elencati e controllati con `./asm`) (esito: `from_uso.pcd`, `STORE_LOCAL x 0` -> `STORE x`; `test_stm1.cpl` usava `var ... const` ed e' stato convertito a `var int i` + `const int j`)
- [x] 4.5 callgrind come in 1.1; verifica: `Ir` per chiamata uguali entro il rumore (esito: `fib(22)` 56.112.314; ciclo di sole chiamate di metodo 164.229.931 -> 164.130.142; ciclo con `STOREX` +5 Ir per `STOREX`, il controllo previsto da D4; tolto l'azzeramento dei bit in `svuota`, che costava 2-3 Ir per chiamata)
- [x] 4.6 `AGENTS.md`: paragrafo sulle costanti (sintassi, `CONST <nome>`, bit nel layout, controlli runtime, invariante "nessuna scrittura per posizione su una costante", nomi di `from` per nome), pcode implementati 130, `CONST` tolto dall'elenco dei non implementati; aggiornare gli esempi `var ... const` in `classi.cpl` e annotare in `purelexical.cpl` §16.2 come e' stato realizzato (la discussione resta come storia delle alternative); verifica: `classi.cpl` non usa piu' la forma vecchia
- [x] 4.7 `make && ./runtest` completo; verifica: exit 0

## Workflow follow-up

- Il commit lo fa l'utente.
- Archiviare la change dopo la revisione (`openspec archive variabili-const`).
