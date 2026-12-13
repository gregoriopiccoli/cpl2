## 1. Compilatore

- [x] 1.1 `varInitApri`: una `const` in uno scope di classe apre l'intervallo di `campi.init` come
  un `var` (tolto il ramo di costanti-classe)
- [x] 1.2 `varInitChiudi`: `STORE_INIT` al posto di `STORE`, `CONST x` dopo `VAR x` nel corpo,
  il nome nel `cost` della classe
- [x] 1.3 messaggio `a constant attribute cannot be inside a with`

## 2. Pcode e interprete

- [x] 2.1 `pcodes.h`/`pcodes.c`: `P_STORE_INIT` 153, `MAX_PCODE` 153
- [x] 2.2 `pcodeStoreInit` + `case P_STORE_INIT` in `makePCode()`; `instanceObj::inizializzaCostante`
  `noinline`
- [x] 2.3 `verify.cpp`: riga in `effetto()`
- [x] 2.4 callgrind `fib(22)` e ciclo di metodi/scritture prima e dopo

## 3. Fixture

- [x] 3.1 `test/costanti_classe.cpl` + `.out` riscritti (valore per istanza, attributi precedenti,
  base, generica, `C.x` nil, `local`, scritture rifiutate, inizializzatore che fallisce)
- [x] 3.2 `test/costanti_classe_err.cpl`: messaggio del `with`
- [x] 3.3 `./runtest` tutto verde; le altre fixture danno lo stesso p-code

## 4. Documentazione

- [x] 4.1 `AGENTS.md`: il paragrafo "Class constants" diventa "Constant attributes"; conteggio dei
  pcode
- [x] 4.2 `classi.cpl` §2, `purelexical.cpl` 16.2, `deptypes.cpl` §2
