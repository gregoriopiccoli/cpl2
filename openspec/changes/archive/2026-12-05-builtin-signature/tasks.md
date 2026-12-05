# Tasks

## 1. Macro e protocollo dei built-in

- [x] 1.1 In `interpreter.cpp` aggiungere il descrittore di parametro (nome internato, tipo cpl2, default) e le macro `P_INT`/`P_STR`/`P_BOOL`, `P_NOTINT`/`P_NOTSTR`/`P_NOTBOOL` e le varianti `_DEF`, con la macro "per ogni elemento" fino a 8 parametri (design D2); verificare con `make` che compili
- [x] 1.2 Riscrivere `builtinArgs` sui descrittori: abbinamento con `abbinaArgomenti`, `too many parameters calling <nome>` oltre il numero di descrittori, assente -> default o `nil`, poi `adattaTipo` + `tipoCompatibile` sempre attivi con l'errore `<nome>: <param>: il valore <v> non e' compatibile con il tipo <T>` (design D3); togliere `presente`, `intero`, `interoOpzionale`, `stringa`, `booleano`; verificare con `make`
- [x] 1.3 Sostituire `BUILTIN_ARGS`/`BUILTIN`/`BUILTINEND`/`ARG_STR` con `BUILTIN_FUNC(ritorno, nome, (parametri))` ... `END_BUILTIN(nome)`, che dichiarano le variabili del corpo (valore per le forme `not`, `std::optional` per le altre); verificare con `grep -n 'BUILTIN_ARGS\|BUILTINEND\|ARG_STR' interpreter.cpp` che non restino usi
- [x] 1.4 Aggiungere `BUILTIN_PROC(nome, (parametri))` con corpo `void` e `ritorna(theNil)` (design D1); verificarla con un built-in di prova temporaneo (per esempio `BUILTIN_PROC(prova, (P_NOTINT(n)))`) su cui controllare a mano `? prova` -> `<proc prova(not int n) -- built-in>`, `prova(1)` come istruzione, `var any x := prova(1)` + `? x` -> `nil`, `prova()` -> errore di tipo; poi rimuoverlo e verificare con `grep -n 'prova' interpreter.cpp` che non resti
- [x] 1.5 `cppFunc`: tenere tipo di ritorno e descrittori, `print()` nella forma `<func <ritorno> <nome>(...) -- built-in>` con i default come letterali, e `trace()` su tipi e default (design D4, D5); verificare con `./interpreter --gc` su un programma che stampa `At` che nessun oggetto risulti perso o sbloccato male

## 2. I tre built-in

- [x] 2.1 Ridichiarare `At` e `RAt` come `BUILTIN_FUNC(int, At, (P_NOTSTR(find), P_NOTSTR(source), P_NOTINT_DEF(occurrence, 1)))` con il corpo che usa le variabili; in `test/at.cpl` aggiungere `? At`, `? RAt` e `? At(source:="casa", find:="a", occurrence:=2)`, con le righe in `test/at.out` e nel commento; verificare con `make && ./runtest`
- [x] 2.2 Ridichiarare `typecheck` come `BUILTIN_FUNC(bool, typecheck, (P_BOOL(on)))`; in `test/typecheck_builtin.cpl` aggiungere `? typecheck(nil)` e `? typecheck` (con le righe in `.out` e commento); verificare con `./runtest`
- [x] 2.3 Aggiornare le attese di `test/thismodule.cpl`/`.out` e `test/qualified_cache.out` alla stampa `<func bool typecheck(bool on) -- built-in>`; verificare con `./runtest` (exit 0)
- [x] 2.4 Aggiornare i commenti di `test/at_err.cpl` ai messaggi nuovi (`At: source: il valore nil ...`, `At: find: il valore 1 ...`, `At: occurrence: il valore true ...`), aggiungere `? At()`, `? At("a","casa",nil)` e `? At(1, "casa")` da eseguire senza `-c`; aggiornare `test/typecheck_builtin_err.cpl` (`typecheck: on: il valore 1 ...`); verificare a mano ogni riga, una chiamata per file, confrontando stderr con il commento

## 3. Documentazione

- [x] 3.1 In `AGENTS.md` riscrivere il paragrafo dei built-in: `BUILTIN_FUNC`/`END_BUILTIN` e le `P_*`, parametri assenti = default o `nil`, obbligatorietà con `not`, controllo sempre attivo con il messaggio delle func pcode, stampa della firma; verificare con `grep -n 'BUILTIN_ARGS\|missing argument\|built-in function>' AGENTS.md` che non restino riferimenti vecchi

## Workflow follow-up

- Archiviare la change dopo la revisione, sincronizzando `builtin-functions`, `type-checking`, `this-module` e `qualified-access`.
