# Tasks

## 1. Base di confronto

- [x] 1.1 `make && ./runtest` verde; copiare `compiler`/`interpreter` attuali e salvare i `.pcd` di tutte le fixture di `test/` e di `e.cpl`, `dep_types.cpl`, `errori.cpl`, `sanitizedSql.cpl` (predicati `with` con `this`) per il confronto byte per byte

## 2. Il pcode nell'interprete

- [x] 2.1 `pcodes.h`/`pcodes.c`: `P_THIS 124`, `MAX_PCODE 124`, testo `THIS`; `make` (rigenera anche `asm`); verificare con un listing scritto a mano il giro binario -> testo -> binario identico
- [x] 2.2 `interpreter.cpp`: virtuale `istanzaThis()` in `contextObj` (`nullptr`), ridefinito in `methVars`/`methFuncVars`; `pcodeThis` (push o `domain_error`) e `case P_THIS` in `makePCode`; verificare con `.pcd` scritti a mano: `THIS` in un metodo restituisce l'istanza (anche ereditato su una derivata), `THIS` al livello del modulo fallisce con il messaggio di D2; `./runtest` verde

## 3. Compilatore

- [x] 3.1 `parser.c`: `"this"` -> `TOK_THIS`, campo `inWithTipo` nel `parserState`, `emitThis()` con le quattro regole di D1; `cpl2.gram`: `ref ::= THIS.`, `with_apri`; `lemon` a exit 0 senza conflitti, `make`; con `./asm` verificare `THIS` in un metodo, `THISMODULE` al livello del modulo e in una func del modulo, `LOAD this` nei predicati `with` (anche dentro un metodo)
- [x] 3.2 Verificare a mano gli errori: `this` in un inizializzatore del corpo di classe (messaggio di D1, codice d'uscita != 0), `var int this := 1` e `this := nil` (errore di sintassi)
- [x] 3.3 Verificare con `./asm` che un metodo che usa solo `this.limite` non emetta `CLASSUSE limite`

## 4. Test e documentazione

- [x] 4.1 `test/this_kw.cpl` + `.out` nello stile di `test/thismodule.cpl` (valore seguito da `=atteso`): tutti gli scenari della spec che girano senza errori (istanza restituita, metodo ereditato, stampa, campo coperto da un parametro, chiamata di un altro metodo, override visto tramite `this`, promozione, passaggio a una func, `this` del modulo e uguaglianza con `thismodule`, nome non bloccato); `./runtest` verde
- [x] 4.2 Ricompilare le fixture e i quattro sorgenti con predicati `with` e confrontarli (`cmp`) con i `.pcd` del punto 1.1: identici
- [x] 4.3 Casi d'errore a runtime verificati a mano e aggiunti alle fixture compile-only: `this.x := "a"` con `--typecheck` in `test/type_check_err.cpl`, `? this.k` (stesso messaggio di `p.k`)
- [x] 4.4 `AGENTS.md`: paragrafo su `this` (scelta a compile time, `THIS` 124 / `THISMODULE`, eccezione dei predicati `with`, errore nel corpo di classe, `istanzaThis()` da ridefinire in ogni frame futuro che esegue un metodo), conteggi dei pcode (124 definiti, 89 implementati); `purelexical.cpl` 11.1: la qualificazione del membro e' `this.x`

## 5. Verifica complessiva

- [x] 5.1 Build pulita dei quattro binari, `./runtest` verde, `fib(32)` contro il riferimento (entro il rumore), `--gc` senza oggetti bloccati in piu' sulla nuova fixture

## Workflow follow-up

- Archiviare il change (sync della nuova spec `this-keyword`) e committare aggiungendo i file esplicitamente.
