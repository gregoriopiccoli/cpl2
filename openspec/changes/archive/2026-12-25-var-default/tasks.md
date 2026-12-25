# Tasks

## 1. Compilatore
- [x] 1.1 `TOK_DEFAULT` solo dopo `var` (con la riga in `testiToken`), grammatica, `cpl2.c`/`cpl2.h` rigenerati senza conflitti (D1)
- [x] 1.2 P-code nei quattro casi: modulo, corpo, blocco, classe; errori di D2 e D3 (D6)
- [x] 1.3 `pcodes.h`, `pcodes.c`, `asm`

## 2. Interprete
- [x] 2.1 Il valore vuoto di un tipo e l'errore `has no default value` (D4, D5)
- [x] 2.2 I tre pcode; l'insieme in `classObj`, ereditato (D6, D7)
- [x] 2.3 `Save` omette i valori vuoti (D8, D9)
- [x] 2.4 Callgrind su `fib(22)`, ciclo di metodi, ciclo `o.x :=`; prova con il GC a ogni allocazione

## 3. verify, traduzione, elaborate
- [x] 3.1 `verify`: valori, costruzione nota, obbligo `default of x` (D10)
- [x] 3.2 `traduci.c`, `misto.c`, `domande.c` (D11)
- [x] 3.3 `elaborate`: scanner e `?` non dedotto (D12)

## 4. Test
- [x] 4.1 `test/var_default.cpl`: ogni tipo, `!`, alias, `with`, blocchi e cicli, classi, eredita', generici, `default` usato come nome, errori a runtime
- [x] 4.2 Salvataggio: omessi, `nil` scritto, `-0.0`, contenitori condivisi, rilettura di un file senza gli attributi vuoti, composto a mano
- [x] 4.3 `test/var_default_err.cpl`, `test/verifica/var_default.cpl` e controesempi, `native_test.sh`, `elaborate_test.sh`
- [x] 4.4 Tutte le suite; `.pcd` delle fixture esistenti identici

## 5. Documenti
- [x] 5.1 Manuali `tipi`, `classi`, `moduli` (4.2), `verify`, `librerie native`, `cpl2 per LLM`; `AGENTS.md`
