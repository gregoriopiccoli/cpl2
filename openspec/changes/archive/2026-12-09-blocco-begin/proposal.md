# Proposta: blocco `begin` con pre e post

## Why

I contratti (`pre`/`post`) si possono scrivere solo in testa a una func, proc o metodo, quindi una
parte di una funzione lunga, o un pezzo di codice di modulo, non può dichiarare cosa si aspetta e cosa
garantisce senza essere estratta in una funzione. Il blocco `begin` è il costrutto generale deciso in
`typedhole.cpl` §4.8: una sezione di codice con un contratto proprio. Servirà anche ai buchi `-?`
(un buco sotto un contratto) e alla verifica per pezzi, ma è utile anche da solo.

## What Changes

- Nuova istruzione, ammessa ovunque è ammessa un'istruzione (livello del modulo, corpi di
  func/proc/metodo, dentro altri blocchi):
  ```
  begin ["descrizione"]
    pre  <cond> [: <msg>]
    post <cond> [: <msg>]
    <istruzioni>
  end
  ```
  L'etichetta tra virgolette è facoltativa: è documentazione, finisce nel p-code e non cambia
  l'esecuzione.
- `pre` e `post` del blocco seguono le regole di quelli delle funzioni: si scrivono solo in testa al
  blocco (righe vuote e commenti ammessi); ogni `pre` si valuta all'ingresso del blocco; ogni `post`
  all'uscita normale dal blocco, dopo l'ultima istruzione, nell'ordine scritto. Messaggi a runtime
  identici: `pre failed`, `pre: <msg>`, `post failed`, `post: <msg>`, `...: the condition is not a
  bool`. Un'uscita per errore non valuta i `post`. Il blocco si lascia solo arrivando a `end` o con
  un'eccezione (niente `return`/`break`, per disegno).
- `old.x` in un `post` del blocco vale `x` all'**ingresso del blocco**, ed è salvato ogni volta che il
  blocco viene eseguito (anche in un ciclo).
- Il blocco è uno **scope di blocco**: le `var` dichiarate dentro non esistono dopo l'`end`.
- `begin` diventa una **parola riservata** (**BREAKING** per un programma che usa `begin` come nome;
  nessun fixture lo fa).
- Il messaggio di un `pre`/`post` fuori posto diventa `'pre' must be at the start of a func, proc,
  method or begin block` (prima: `... of a func, proc or method body`).
- Un `begin` senza `end` ha la nota `'begin' opened here has no matching 'end'`, e la sessione
  interattiva aspetta la riga successiva come per gli altri blocchi aperti.
- Due pcode nuovi, `BEGIN <etichetta>` e `ENDBEGIN`, che segnano inizio e fine del blocco nel p-code.
  A runtime non fanno nulla: servono a `verify` (e in futuro ai buchi) per riconoscere i contratti del
  blocco.
- `verify`: un `pre` del blocco è un **obbligo** nel punto in cui si entra nel blocco (oggi un `PRE`
  dentro un'unità è un'ipotesi della funzione), un `post` del blocco è un obbligo all'uscita; i
  contratti di un blocco non entrano nella testa o nella coda della funzione che lo contiene.

## Capabilities

### New Capabilities

- `begin-block`: il blocco `begin ... end` con etichetta facoltativa, i suoi `pre`/`post`, `old` del
  blocco, lo scope, i pcode `BEGIN`/`ENDBEGIN`.

### Modified Capabilities

- `function-contracts`: `pre`/`post` sono ammessi anche in testa a un blocco `begin`; cambia il
  messaggio dell'errore di posizione.
- `block-scope`: il corpo di un `begin` è un blocco.
- `syntax-diagnostics`: `begin` entra nella pila dei blocchi aperti (nota a fine file).
- `contract-verifier`: obblighi `pre` e `post` dei blocchi `begin`; testa e coda delle funzioni
  escludono i contratti dei blocchi.

## Impact

- `cpl2.gram`: istruzione `begin`, testa con l'etichetta facoltativa; `cpl2.c`/`cpl2.h` rigenerati.
- `parser.c`: parola riservata `begin` (`TOK_BEGIN`, riga in `testiToken[]`), testa dei contratti
  (`testaCorpo`) aperta anche dopo la riga di un `begin`, una pila di stati dei contratti
  (intervalli dei `post` e degli `old`, oggi uno solo per funzione), `old` con nome nascosto unico per
  blocco, `tracciaBlocchi`, nuovo messaggio di posizione.
- `pcodes.h`/`pcodes.c`: `P_BEGIN` 143, `P_ENDBEGIN` 144, `MAX_PCODE` 144.
- `interpreter.cpp`: i due pcode (nessuna azione), `case` in `makePCode()`; implementati 133 su 144.
- `verify.cpp`: `effetto()` dei due pcode, obblighi dei contratti di blocco, `dividiInUnita` che salta
  i blocchi nel calcolo di testa e coda.
- Test: fixture nuovo `test/blocco_begin.cpl` + `.out` (errori runtime in `try`/`catch`),
  `test/blocco_begin_err.cpl` compile-only, un caso in `test/verifica/` con il suo `.ver`;
  `cmp` del p-code dei fixture esistenti (invariato, salvo il messaggio di errore che non è nel
  p-code); `repl_test.sh`.
- `AGENTS.md`: paragrafo sul blocco `begin`, contratti, pcode (144, implementati 133), `verify`.
