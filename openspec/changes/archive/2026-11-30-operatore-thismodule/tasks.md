# Tasks

## 1. Base di confronto

- [x] 1.1 `make && ./runtest` verde; copiare `compiler` e `interpreter` attuali (riferimento) e salvare i `.pcd` di tutte le fixture di `test/` compilati con il compilatore di riferimento, per il confronto byte per byte del punto 4.2

## 2. Il pcode nell'interprete

- [x] 2.1 `pcodes.h`/`pcodes.c`: `P_THISMODULE 123`, `MAX_PCODE 123`, `pcodetxt[P_THISMODULE]="THISMODULE"`; `touch asm.c && make`; verificare con un listing scritto a mano che `./asm` converta `THISMODULE` in binario e ritorno byte per byte
- [x] 2.2 `pcodeinterp.h`: campo `contextObj* modulo=nullptr` in `pcodeProgram`; impostarlo in `sys::loadModule` (dopo `new moduleObj`) e in `runPCode` (D1); `make` e `./runtest` verdi
- [x] 2.3 `interpreter.cpp`: classe `pcodeThisModule` (push di `interpreter.prg->modulo`, `domain_error` se `nullptr`) e `case P_THISMODULE` in `makePCode`; verificare con `.pcd` scritti a mano (`THISMODULE`, `LOADX x`, `PRINT`...) lettura, `STOREX`, stampa `<module ...>` e, da un modulo importato, che il valore sia quel modulo

## 3. Compilatore

- [x] 3.1 `parser.c`: `"thismodule"` -> `TOK_THISMODULE` nel lexer; `cpl2.gram`: `ref ::= THISMODULE. {emit(P_THISMODULE);}`; rigenerare con `lemon` (exit 0, nessun conflitto) e `make`; verificare con `./asm` che `thismodule.x`, `thismodule.x := 1`, `thismodule.f(1)` e `var any m := thismodule` diano `THISMODULE` seguito da `LOADX`/`STOREX`/`CALL`/`VAR_STORE`
- [x] 3.2 Verificare a mano gli errori di sintassi della spec: `var int thismodule := 1`, `proc p(int thismodule)` e `thismodule := 1` fanno uscire il compilatore con codice diverso da 0 e `syntax error at line N!` su stderr
- [x] 3.3 Verificare con `./asm` (D4) che un metodo che usa solo `thismodule.limite` non emetta `CLASSUSE limite`, e che lo emetta se usa anche `limite` nudo

## 4. Test e documentazione

- [x] 4.1 `test/tm_mod.cpl` + `.out` (modulo importato, compilato prima per ordine di nome come `qc_mod`) e `test/tm_uso.cpl` + `.out`: tutti gli scenari della spec che girano senza errori (stampa al livello del modulo e nel modulo importato, stesso valore del simbolo di import, metodo ereditato da `tm_mod.B` contro metodo della derivata, coperture da parametro/locale/campo, assegnamenti da proc e da metodo, promozione, chiamata qualificata, valore memorizzato e passato, `thismodule.hello`, derivata con membro `limite` accettata); `.out` controllato a mano riga per riga; `./runtest` verde
- [x] 4.2 Ricompilare le fixture esistenti con il nuovo compilatore e confrontarle (`cmp`) con i `.pcd` del punto 1.1: identiche; i `.pcd` vecchi (`test/q2.pcd`) girano con lo stesso output
- [x] 4.3 Casi d'errore verificati a mano e aggiunti alle fixture compile-only: `thismodule.g := "a"` con `--typecheck` in `test/type_check_err.cpl` (stesso messaggio di `g := "a"`), `? thismodule.k` (stesso messaggio della lettura di `k` per nome), uso nudo + qualificato di `limite` in `test/nomi_bloccati_err.cpl` (la creazione della derivata fallisce come oggi); un `.pcd` con `THISMODULE` eseguito dall'interprete di riferimento si ferma con `pcode not implemented`
- [x] 4.4 `AGENTS.md`: `thismodule` (parola riservata, valore lessicale preso da `pcodeProgram::modulo`, accesso via `LOADX`/`STOREX`, nessun `CLASSUSE`), obbligo di impostare `modulo` in ogni nuovo `pcodeProgram` che esegue un modulo, conteggi dei pcode (123 definiti, uno in piu' implementato in `makePCode`); `purelexical.cpl` 11.1: annotare che la qualificazione del proprio modulo e' `thismodule`

## 5. Verifica complessiva

- [x] 5.1 `make && ./runtest` verde da build pulita dei quattro binari; `fib(32)` con interprete nuovo e di riferimento (stessi tempi entro il rumore: il pcode non tocca il percorso caldo); `--gc` senza frame o moduli in piu' bloccati

## Workflow follow-up

- Archiviare il change (sync della nuova spec `this-module`) e poi committare sorgenti, `cpl2.c`/`cpl2.h`, fixture e documentazione aggiungendo i file esplicitamente.
