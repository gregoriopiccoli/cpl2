## 1. Confronto concatenato

- [x] 1.1 `pcodeCatena<op1,op2>` e i `case` di `P_LT_LT`, `P_LE_LE`, `P_LT_LE`, `P_LE_LT` in `makePCode()` (D1); verifica: gli scenari di `specs/chained-comparison` a mano, `./runtest` verde

## 2. Assert

- [x] 2.1 `pcodeAssert` e il `case P_ASSERT` (D2); verifica: gli scenari di `specs/assert-statement` a mano, con e senza `-c`

## 3. Fixture, documenti, verifica

- [x] 3.1 `test/confronto_concatenato.cpl` + `.out` (le quattro forme, estremi, int/float, date, ordine di valutazione e assenza di corto circuito con func che stampano); verifica: `./runtest` lo passa
- [x] 3.2 `test/assert.cpl` + `.out` (assert veri al livello del modulo e in un metodo `Slice` alla `deptypes.cpl`, con e senza messaggio) e `test/assert_err.cpl` di sola compilazione con l'errore atteso di ogni riga nei commenti (falso senza messaggio, con messaggio stringa e non stringa, condizione non bool, `Slice` fuori dai limiti, confronto concatenato con operandi non confrontabili); verifica: `./runtest` passa e ogni riga di `assert_err.cpl` provata a mano da' il messaggio del commento
- [x] 3.3 `AGENTS.md`: togliere confronto concatenato e `assert` dall'elenco dei costrutti che non girano (e correggere il conteggio dei pcode implementati), descrivere i due costrutti; verifica: lettura, e il conteggio coincide con i `case` di `makePCode()`
- [x] 3.4 `make && ./runtest`, `./interpreter -t`; verifica: tutto verde
- [x] 3.5 `openspec validate confronto-assert --strict`; verifica: valido

## Workflow follow-up

- Commit a cura dell'utente.
- Archiviare la change dopo la revisione.
- In `deptypes.cpl` scrivere `assert 0<=idx<dim : "Out of bounds"` (oggi e' `assert(...)`, un
  errore di sintassi).
- Change successive: i parametri delle classi (`[T, int dim]`), catene piu' lunghe e con `>`/`>=`,
  `require`/`ensure`/`pre`/`post`.
