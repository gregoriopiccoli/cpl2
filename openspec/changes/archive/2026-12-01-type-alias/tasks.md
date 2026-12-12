# Tasks

## 1. Base di confronto

- [x] 1.1 `make && ./runtest` verde; salvare una copia dei `.pcd` di tutte le fixture di `test/` (compilate con il `compiler` attuale) per il confronto byte per byte del punto 4.4; verifica: `./runtest` esce 0 e le copie esistono

## 2. Interprete

- [x] 2.1 `pcodes.h`/`pcodes.c`: `P_TYPEDECL 126`, `MAX_PCODE 126`, testo `TYPEDECL`; `touch asm.c && make` (il Makefile non ricostruisce `asm` da solo); verifica: con un listing scritto a mano il giro binario -> testo -> binario e' identico e `./asm` stampa `TYPEDECL <nome>`
- [x] 2.2 `interpreter.cpp`: classe `pcodeTypeDecl` (interning, `exec` = `context->add(nome, theNil, tipo)` e `sp--`) e `case P_TYPEDECL` in `makePCode`; verifica: con `.pcd` scritti a mano `INT_TYPE ARRAY_TYPE TYPEDECL int_a` la lettura di `int_a` da' `array[int]`, un secondo `TYPEDECL` sullo stesso nome da' `name already in context`, l'uso prima da' `name not found`, `--gc` su un tipo composto non segnala errori; `./runtest` verde
- [x] 2.3 Verificare che i rami esistenti trattino l'alias senza modifiche: con `.pcd` a mano, `--typecheck` accetta/rifiuta come `array[int]`, `is` scende negli elementi (`[1,"a"]` -> `false`), unione e `not` funzionano; verifica: nessuna modifica a `tipoCompatibile`, `tipoIs`, `adattaTipo` e comportamenti attesi dalla spec

## 3. Compilatore

- [x] 3.1 `parser.c`: helper `emitTipoAlias` (emette `P_TYPEDECL` e chiama `scopeDichiara`); `cpl2.gram`: azione di `typedecl` che lo usa al posto del `COMMENT`; `lemon` esce 0 senza conflitti, `make`; rigenerare e committare `cpl2.c`/`cpl2.h`; verifica con `./asm`: `type array[int] int_a` produce `INT_TYPE`, `ARRAY_TYPE`, `TYPEDECL int_a`, gli usi successivi nello stesso modulo danno `LOAD_LOCAL`/`LOAD_MODULE` e quelli precedenti `LOAD`
- [x] 3.2 Verificare l'ambito: `type` al livello del modulo compila; `type` nel corpo di una func e nel corpo di una classe danno `syntax error` con la riga e codice di uscita del compilatore maggiore di zero; verifica: tre sorgenti di prova compilati a mano con esito atteso
- [x] 3.3 Verificare le forme e i moduli: alias di un alias (`type int_a int_b`), `array[int|str]`, `tuple[int,str]`, `(int:str)`, `int`, `int not`; e `import q` + `var q.int_a x := [1,2]` + `? (x is q.int_a)`; verifica: output e p-code come da spec (`TYPEDECL`, `LOAD q` + `LOADX int_a`)

## 4. Test e documentazione

- [x] 4.1 `test/type_alias.cpl` + `.out` (full) con gli scenari della spec: dichiarazione e stampa del tipo, variabile e parametro, unione e `not`, `is` profondo, alias di un alias, tipi composti, tipo di base; verifica: `./runtest` verde
- [x] 4.2 Fixture cross-module: `test/type_alias_mod.cpl` + `.out` (dichiara `type array[int] int_a` e stampa `? int_a`) e `test/type_alias_uso.cpl` + `.out` (`import`, `var q.int_a x := [4,5]`, `? x`, `? (x is q.int_a)`); il nome `type_alias_mod` precede `type_alias_uso` in ordine alfabetico, quindi il modulo e' compilato prima; verifica: `./runtest` verde
- [x] 4.3 `test/type_alias_err.cpl` (compile-only) con i casi d'errore runtime e l'atteso nei commenti: nome gia' presente, uso prima della dichiarazione; verifica: compila (exit 0) e i due casi sono provati a mano uno alla volta con `./interpreter --typecheck`
- [x] 4.4 Ricompilare tutte le fixture di `test/` e confrontarle con i `.pcd` del punto 1.1: identiche tranne `test_stm1.cpl`, l'unica fixture che usa gia' `type` (`type int|array[tuple[int,int]] i_or_a`, di sola compilazione): li' il `COMMENT` diventa `TYPEDECL i_or_a` e le posizioni dei nomi successivi slittano di 1, come atteso; verifica: `cmp` silenzioso su ogni coppia e `diff` dei listing di `test_stm1` che mostra solo `TYPEDECL` e gli scarti di posizione
- [x] 4.5 `AGENTS.md`: paragrafo sugli alias di tipo (p-code `TYPEDECL` 126, nome senza tipo che vale l'oggetto tipo, solo top-level, `q.int_a`, limiti su `with`/nominale/generici), `type` tolto dall'elenco dei costrutti che compilano senza girare se vi compare, conteggi dei p-code aggiornati; verifica: rilettura del paragrafo e conteggi coerenti con `pcodes.h`

## 5. Verifica complessiva

- [x] 5.1 Build pulita dei quattro binari, `./runtest` verde, `fib(32)` contro il riferimento (entro il rumore), `--gc` sulla nuova fixture senza oggetti bloccati in piu'; verifica: esiti dei comandi

## Workflow follow-up

- Archiviare il change (sync di `type-alias` nelle spec principali) e committare aggiungendo i file esplicitamente.
