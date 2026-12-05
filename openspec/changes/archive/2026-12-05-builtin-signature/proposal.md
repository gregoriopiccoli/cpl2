# Proposal

## Why

Oggi la firma di un built-in è sparsa: `BUILTIN_ARGS(At,2,3,"find","source","occurrence")`
dichiara solo nomi e conteggi (da tenere allineati a mano), mentre tipi, default e tipo di
ritorno compaiono soltanto nel corpo (`ARG_STR`, `args.interoOpzionale(2,"occurrence",1)`,
`RETURN_INT`). Ne seguono tre difetti:

- il nome `BUILTIN_ARGS` dice "ha argomenti", non "definisce una func";
- gli opzionali non hanno una forma dichiarativa: il default è un argomento passato nel corpo;
- `print()` di un built-in non può mostrare la firma (`<At: built-in function>`), mentre una func
  pcode la stampa (`<func int q1.doppio(int x) -- pcode>`).

Inoltre i built-in hanno una regola propria per i parametri obbligatori (`min`, errore
`missing parameter`), diversa da quella delle func pcode, dove ogni parametro non passato vale
il suo default o `nil` e l'obbligatorietà si esprime col tipo `not`.

## What Changes

- La firma di un built-in si dichiara tutta nella macro di definizione: tipo di ritorno, nome e,
  per ogni parametro, tipo cpl2 (anche `not`), nome ed eventuale default. Le macro diventano
  `BUILTIN_FUNC(...)` ... `END_BUILTIN(...)`; `BUILTIN_ARGS`, `BUILTIN`, `BUILTINEND`, `ARG_STR`
  e `args.interoOpzionale` spariscono. Numero minimo e massimo di parametri non si scrivono più.
- Nuova macro `BUILTIN_PROC(nome, (parametri))` per i built-in senza risultato: il corpo non
  restituisce niente, la chiamata lascia `nil` come una proc pcode, e la stampa è
  `<proc <nome>(...) -- built-in>`. Oggi nessun built-in la usa.
- **BREAKING** I parametri dei built-in seguono la regola delle func pcode: un parametro non
  passato vale il suo default, o `nil` se non ne ha; l'obbligatorietà si dichiara col tipo `not`.
  L'errore `missing parameter '<p>' calling <built-in>` non esiste più per i built-in: un
  parametro `not` mancante è un errore di tipo.
- **BREAKING** Il messaggio d'errore di tipo di un argomento diventa quello delle func pcode con il
  nome del built-in davanti: `At: find: il valore 1 non e' compatibile con il tipo not str`
  (prima `At: il parametro 'find' non e' una str`). Il controllo resta sempre attivo e stretto,
  indipendente da `--typecheck`.
- Le firme attuali diventano `At(not str find, not str source, not int occurrence:=1)`,
  `RAt(...)` uguale, `typecheck(bool on)`. Per `typecheck`, `nil` esplicito vale come argomento
  assente (interroga senza cambiare).
- **BREAKING** `print()` di un built-in stampa la firma come una func pcode:
  `<func int At(not str find, not str source, not int occurrence:=1) -- built-in>`,
  `<func bool typecheck(bool on) -- built-in>`.
- Fuori perimetro: un built-in proc vero (la macro c'è, il primo arriverà quando serve), il
  controllo a runtime del tipo restituito, la stampa dei default nelle func pcode (il default è
  un'espressione p-code, non un valore) e la stampa di `any` come `nil` nella firma delle func
  pcode.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `builtin-functions`: i parametri non passati valgono default o `nil`, l'obbligatorietà passa
  dal tipo `not`, nuovi messaggi d'errore, nuovo requisito sulla stampa della firma.
- `type-checking`: il requisito del built-in `typecheck` cambia il messaggio d'errore e
  aggiunge `typecheck(nil)`.
- `this-module`: lo scenario "builtin" stampa ancora `<hello: built-in function>`, ma `hello`
  non esiste più; passa a `typecheck` con la stampa nuova.
- `qualified-access`: stesso scenario stantio con `hello`, stesso aggiornamento.

## Impact

- `interpreter.cpp`: macro dei built-in, `builtinArgs` (abbinamento, default, controllo di tipo),
  `cppFunc::print()`, le tre definizioni `typecheck`, `At`, `RAt`.
- Test: `test/at.cpl`/`at.out` (stampa della firma), `test/at_err.cpl` e
  `test/typecheck_builtin_err.cpl` (messaggi nei commenti), `test/thismodule.cpl`/`.out` e
  `test/qualified_cache.out` (stampano `typecheck`), `test/typecheck_builtin.cpl` (`nil`).
- `AGENTS.md`: il paragrafo sui built-in (macro, regole dei parametri, stampa).
- Nessun p-code nuovo, nessun cambiamento a compilatore, grammatica o formato `.pcd`.
