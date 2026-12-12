# Proposal

## Why

La grammatica ha accumulato sei costrutti per i contratti (`assert`, `pre`, `post`, `invariant`,
`require`, `ensure`) con significati sovrapposti: `require`/`ensure` compilano e non controllano
nulla, `pre`/`post` sono istruzioni ammesse ovunque e falliscono a runtime con `pcode not
implemented`, `old` e la lettura di `result` non girano. Serve un insieme minimo, un costrutto per
posizione, con nomi che non confondano chi viene da Eiffel/Dafny/SPARK (dove `require`/`ensure`
sono pre/postcondizioni).

## What Changes

- `pre <cond> [: <msg>]` e `post <cond> [: <msg>]` diventano il contratto di una func, proc o
  metodo: ammessi **solo in testa al corpo**, prima di ogni altra istruzione. Il `pre` si controlla
  all'ingresso (dopo il binding dei parametri), il `post` a ogni uscita normale dal corpo.
- Nel `post`, `old.x` è il valore che il nome `x` aveva all'ingresso nella chiamata, e `result` il
  risultato della func.
- **Lettura di `result`** in tutto il corpo di una func (oggi `pcode not implemented`): il valore
  assegnato finora, `nil` se non ancora assegnato.
- **Nuova istruzione `assume <cond> [: <msg>]`**: un fatto che il programmatore dà per vero. Oggi
  si controlla a runtime come `assert` (con il suo messaggio); un futuro dimostratore lo userà senza
  dimostrarlo.
- **BREAKING**: `require` ed `ensure` non sono più parole riservate (prima compilavano senza
  effetto); `pre`/`post` fuori dalla testa di un corpo (a metà corpo, a livello di modulo) sono un
  errore di compilazione; `old` fuori da un `post` è un errore di compilazione.
- Messaggi a runtime come `assert`: `pre fallita`, `pre: <msg>`, `post fallita`, `post: <msg>`,
  `assume fallito`, `assume: <msg>`, `<costrutto>: la condizione non e' un bool`.
- Nessun costo per le funzioni senza contratti.

## Capabilities

### New Capabilities
- `function-contracts`: `pre`/`post` in testa al corpo, quando si controllano, `old`, `result` nel
  `post`, errori di compilazione e a runtime.
- `assume-statement`: l'istruzione `assume`.
- `result-read`: lettura di `result` nel corpo di una func.

### Modified Capabilities
<!-- nessuna: assert resta com'e' -->

## Impact

- `cpl2.gram`: `pre`/`post` fuori da `stm`, testa del corpo di func/proc; `old.x` come
  `OLD DOT ID`; `assume`; tolti `require_stm`/`ensure_stm`. Rigenerare `cpl2.c`/`cpl2.h`.
- `parser.c`: lessico (`assume` sì, `require`/`ensure` no), `testiToken[]`, spostamento del p-code
  dei `post` prima di `ENDPROC`/`ENDFUNC` (`emit_rotate`), variabili nascoste per `old`, errori.
- `pcodes.h`/`pcodes.c`: `ASSUME` (132), `MAX_PCODE` 132.
- `interpreter.cpp`: `PRE`, `POST`, `ASSUME` (come `pcodeAssert`), `LOAD_RESULT`.
- `test/test_stm1.cpl`: i `pre`/`post` a livello di modulo spostati in una proc.
- `AGENTS.md`: pcode implementati 113 -> 117 su 132, paragrafo sui contratti.
- Fixture `test/contratti.cpl`/`.out`, `test/contratti_err.cpl`.
