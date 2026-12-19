# Design

## Context

`result` di una func vive in `funcVars::result_value`, `nil` all'inizio; `STORE_RESULT` passa da
`store_result`, che adatta e (con `--typecheck`) controlla il valore contro il tipo del risultato
(`checkTipo`, messaggio `result: value ... is not compatible with type ...`). Nessuno controlla il
valore se il corpo non assegna mai `result`. `ENDFUNC` e' nel percorso veloce di `run()`
(`pcodejump[P_ENDFUNC]`, `p_endfunc`: mette `stop`), e anche `pcodeEndFunc::exec` mette solo `stop`.
I `post` sono spostati dal compilatore in fondo al corpo, prima di `ENDFUNC`, con il loro `LINE`:
la riga di `ENDFUNC` e' quella dell'`end`, o quella dell'ultimo `post` se la func ne ha.

In `verify` il risultato di una chiamata risolta e' `conNil(ris)` (un valore del tipo o nil), non nil
solo quando i riassunti (`Unita::risNonNil`) dimostrano che il corpo assegna sempre; la chiamata di
un valore di tipo astratto (aggiunta il 2026-12-19) fa lo stesso senza riassunti.

## Goals / Non-Goals

**Goals:**
- Con `-c`, una func `T!` non restituisce mai `nil`.
- `verify` lo usa (risultati non nil) e lo controlla (obbligo alla fine della func).
- Nessun costo senza `-c` oltre un test del flag a `ENDFUNC`.

**Non-Goals:**
- Un errore di compilazione per una func che non assegna `result` (serve l'analisi dei cammini:
  e' quello che fa `verify`).
- Un controllo senza `-c`, un valore di default del risultato.

## Decisions

### D1. Il controllo a `ENDFUNC`, fuori linea
Nel salto `p_endfunc` di `run()` e in `pcodeEndFunc::exec`: `if (tipocheckOpzione) context->
controllaFine();` (un virtuale di `contextObj`, vuoto di default; `funcVars`/`methFuncVars` lo
ridefiniscono), `noinline`/`cold` nel corpo: se `result_value == theNil` e il tipo del risultato non e'
`nullptr`/`any`, chiama lo stesso controllo di `store_result` con `nil` (`checkTipo` del risultato),
quindi stessi messaggi, stesse regole (`!`, unioni, predicati `with` che girano con `this = nil`, una
classe, un'istanziazione). L'eccezione nasce con il `pc` su `ENDFUNC`, quindi la riga e' l'ultimo
`LINE` prima di `ENDFUNC` (D2 del contesto). Va misurato con callgrind: `ENDFUNC` gira a ogni
chiamata di func (`fib(22)`); se il test del flag nel salto costa piu' di un paio di istruzioni, la
variante e' marcare a `makeProcOrFunc` le func con un risultato che rifiuta nil e testare quel flag
del frame (copiato come `risultatoAdattabile`).

Alternative scartate: controllare in `procObj::call` dopo il ritorno (percorso delle chiamate,
fragile per l'inlining: AGENTS.md); un pcode nuovo emesso dal compilatore prima di `ENDFUNC` (cambia il
p-code di ogni func e non coprirebbe i `.pcd` gia' compilati).

### D2. Uscite per eccezione
Un'eccezione non passa da `ENDFUNC`: nessun controllo, come chiede la spec.

### D3. P-code vecchio e `-c`
Nessun cambio di formato: il controllo e' dell'interprete, acceso dall'opzione `-c` di
quell'esecuzione, come ogni altro controllo di tipo aggiunto nel tempo. Un `.pcd` vecchio eseguito con
`-c` che restituiva `nil` da una func `T!` ora si ferma: e' un controllo di tipo in piu', non un
significato diverso del p-code, quindi `PCODE_VERSIONE` resta. Da confermare con il proprietario se
lo si considera un cambio di comportamento da evitare per i `.pcd` vecchi (allora il controllo
andrebbe legato alla versione del p-code, che oggi l'interprete non conserva per programma).

### D4. `verify`: obbligo alla fine
A `ENDFUNC` di un'unita' func (modo `M_UNITA`) con `Unita::ris` non nil (`T_INTN`, `T_BOOLN`,
`T_CLSN`, `T_OTHERN`) e `risPar < 0` (non un parametro di tipo): l'obbligo `type of result` con `ok =
not tag(result) = 0`, sulla riga corrente. Un tipo sconosciuto (`T_UNK`: unioni, `with`) non da'
obbligo. Nei riassunti (`riassunti()`) l'obbligo si scarta come gli altri.

### D5. `verify`: il risultato delle chiamate
In `chiamataRisolta` `rt = ris` (non `conNil(ris)`) quando `ris` esclude nil; altrimenti come oggi
(con `risNonNil` dai riassunti). Nella chiamata di un valore di tipo astratto `@a` lo stesso con il
tipo del risultato di `a`. Corretto per un'esecuzione con `-c`, la sola che `verify` promette
(`proved` non e' mai sbagliato con `--typecheck`).

## Risks / Trade-offs

- **Comportamento con `-c`**: programmi che restituivano `nil` da una func `T!` si fermano. E' lo scopo;
  `runtest` gira con `-c`, quindi un fixture che lo fa lo mostra subito.
- **Riga dell'errore** con i `post` in coda: e' quella dell'ultimo `post`, non dell'`end` (D1).
- **`.ver`**: gli obblighi nuovi e i risultati non nil cambiano i rapporti di alcuni test di `verify`
  (piu' `proved`, qualche `type of result` nuovo): ogni differenza va controllata, i `refuted` nuovi
  aggiunti a `controesempi.cpl`.
