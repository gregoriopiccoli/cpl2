# Proposal

## Why

`enum` e' gia' nella grammatica (`enum alfa a1,a2,a3`, al livello del modulo e nel corpo di
una classe) ma compila solo a un commento (`# da fare enum ...`): il nome non esiste a runtime
e `var alfa a := alfa.a1` fallisce. Serve un modo per dichiarare un insieme chiuso di valori
con nome, usarlo come tipo delle variabili e farsi segnalare da `--typecheck` un valore di
un'altra enum (`a := beta.b3` su una variabile `alfa`). L'esempio di riferimento e'
`enum.cpl` nella radice.

## What Changes

- `enum alfa a1,a2,a3` dichiara il nome `alfa` nel contesto corrente (modulo o classe), come
  una classe: un tipo enum con i valori `a1`, `a2`, `a3` in ordine di dichiarazione.
- `alfa.a1` legge un valore; i valori non si assegnano (`alfa.a1 := x` e' un errore) e un
  nome che non e' un valore dell'enum e' un errore.
- Un valore stampa `alfa.a1`; il tipo stampa `alfa`.
- Confronti: solo `=` e `<>`. Ogni valore e' uguale solo a se stesso; valori di enum diverse
  (o un valore e un non-enum) sono diversi. `< <= > >=`, aritmetica e `not` sono errori.
- `alfa` usato come tipo (`var alfa a`, parametri, risultato di func, unioni, `not alfa`):
  con `--typecheck` accetta solo i valori di `alfa` (e `nil` se il tipo non e' `not`), con le
  regole e il messaggio d'errore degli altri tipi.
- `(e is alfa)` / `is(e, alfa)`: vero solo per un valore di `alfa`, falso per `nil`.
- `switch`: `case alfa.a1, alfa.a2` (anche `C.colore.rosso`, `mod.alfa.a1`).
- `for each v in alfa` visita i valori in ordine di dichiarazione; un'enum non ha chiave
  (`for each v,k in alfa` e' un errore, come per le tuple). Anche nelle comprehension.
- `enum` nel corpo di una classe diventa un membro della classe: `C.colore.rosso`,
  `istanza.colore.rosso`, e nei metodi `colore` nudo; ereditato dalle derivate.
- Nuovo pcode `ENUM` (125) con operando `<nome> <valore> <valore> ...`.
- Correzione di un difetto preesistente emerso durante l'implementazione: il tipo di un
  parametro (`proc p(Px x)`, `proc p(alfa x)`) veniva cercato solo tra i builtin
  (`name not found`) e l'errore lasciava l'interprete con il contesto sbagliato (segfault).
  Ora si cerca nel contesto della dichiarazione e il contesto viene ripristinato.

Fuori perimetro: ordinale/ordinamento, conversione da/verso int o str, valori con dati
associati, enum come chiave di dict con identita' (la chiave resta il `print()` del valore),
il controllo di tipo statico nel compilatore.

## Capabilities

### New Capabilities
- `enum-types`: dichiarazione delle enum (modulo e classe), accesso e stampa dei valori,
  confronto, enum come tipo (`--typecheck`, `is`), uso in `switch` e `for each`.

### Modified Capabilities
- `switch-statement`: `case` accetta anche un riferimento qualificato a un valore
  (`alfa.a1`), oltre alle costanti int/str/bool/nil.
- `foreach-statement`: `for each` accetta anche un'enum (valori in ordine, senza chiave).
- `type-checking`: i tipi dei parametri si risolvono nel contesto della dichiarazione (classi
  ed enum come tipi di parametro).

## Impact

- `cpl2.gram`: azione di `enum` (emette `ENUM`, dichiara il nome nello scope),
  `enum_list` che accumula i nomi; `case_const ::= dottedid DOT ID.`; rigenerare e
  committare `cpl2.c`/`cpl2.h`.
- `pcodes.h`/`pcodes.c`: `P_ENUM 125`, `MAX_PCODE 125`.
- `interpreter.cpp`: classi `enumType` e `enumVal`, `pcodeEnum`, rami enum in
  `tipoCompatibile`, `tipoIs`, `nuovoIter`.
- Test: `enum.cpl` della radice diventa `test/enum.cpl` + `.out` (esteso); il caso d'errore
  di tipo va in `test/type_check_err.cpl`.
- `AGENTS.md`: `enum` tolto dall'elenco dei costrutti che compilano senza girare.
