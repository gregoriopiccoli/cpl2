# Design: attributi costanti

## Context

- Un attributo `var T x := e` emette `VAR x` nel corpo della classe e sposta `LINE`, `<e>`,
  `STORE x`, `POP` nel metodo nascosto `campi.init` (change inizializzatori-attributi), che
  `costruisci` esegue per ogni istanza prima di `Init`.
- costanti-classe ha fatto di `const` nel corpo di una classe un `VAR_STORE x` + `CONST x`
  valutato una volta nel corpo. Il bit `FLAG_COSTANTE` sta nel layout della classe, condiviso
  dalle istanze, e `instanceObj::storeDirect` (quindi `STORE` per nome dentro un metodo, il
  colpo di cache di `STOREX`) rifiuta ogni scrittura su un nome con il bit.
- Il problema che costanti-classe aveva evitato: se il bit c'è dall'inizio, anche la scrittura di
  `campi.init` viene rifiutata.

## Goals / Non-Goals

**Goals:**
- `const` nel corpo di una classe = attributo `var` con l'inizializzatore per istanza, poi non più
  assegnabile.
- Nessun costo su chiamate, letture e scritture degli attributi normali.

**Non-Goals:**
- Il valore assegnato in `Init` (resta un errore di compilazione: il valore si dà solo nella
  dichiarazione).
- Una costante letta dalla classe (`C.x`): per quella c'è la `const` del modulo.
- Ridefinire un attributo costante in una derivata.

## Decisions

### D1. Stessa strada degli inizializzatori, con `STORE_INIT`

Il compilatore tratta la `const` come un `var` inizializzato, con due differenze:

```
class C                      CLASS C
  const int id := f()        VAR id, CONST id                  (nel corpo della classe)
end                          ...
                             PROC campi.init ENDPARM
                               LINE 2, LOAD f, CALL 0, STORE_INIT id, POP
                             ENDPROC
```

- `CONST id` subito dopo `VAR id`, prima dell'intervallo: marca il nome nel layout della classe.
- `STORE_INIT id` al posto di `STORE id`: scrive nell'istanza del metodo (`istanzaThis()`) senza
  guardare il bit, materializzando lo slot come `storeDirect`, poi `storeSlot` (adattamento,
  `--typecheck`).
- Il nome entra nel `cost` dello scope della classe (`nomeCostante`), così `id := ...` in un metodo,
  `Init` compreso, è l'errore di compilazione esistente.

*Alternativa scartata:* un flag "già inizializzato" per istanza, controllato da `storeDirect`.
Costerebbe a ogni scrittura di attributo e un vettore per istanza.

*Alternativa scartata:* marcare il bit solo dopo `campi.init`. Il layout è della classe, non
dell'istanza: il bit non può essere acceso per un'istanza e spento per un'altra.

### D2. `STORE_INIT` è sicuro perché solo `campi.init` lo contiene

Il compilatore lo emette solo nell'intervallo di un inizializzatore, che finisce sempre in
`campi.init`: un nome con il punto che il sorgente non può scrivere né chiamare. Un `.pcd` scritto
a mano potrebbe usarlo altrove: allora scrive l'attributo dell'istanza del metodo corrente, ed è un
errore fuori da un metodo (`STORE_INIT: not inside a method`); non tocca altri contesti.

### D3. `inizializzaCostante` è fuori linea

AGENTS.md documenta che un altro chiamante di `storeSlot` vicino a `storeDirect` ha già fatto
smettere a gcc di inlinarlo (+1% `Ir`). La nuova funzione è `noinline`; callgrind prima e dopo:
`fib(22)` 55.296.140 -> 55.296.309, ciclo di metodi e scritture di attributi 467.144.253 ->
467.144.434 (solo avvio).

### D4. Niente in `pcodeRiscritto`

La regola di AGENTS.md ("un pcode che nomina una variabile va in `pcodeRiscritto`") serve alle
variabili della testa di una comprehension. `STORE_INIT` nomina sempre un attributo e sta dopo
l'espressione dell'inizializzatore, mai dentro una comprehension: riscriverlo in `STORE_LOCAL`
sarebbe sbagliato.

### D5. P-code

Un pcode nuovo (153) che nessun `.pcd` precedente contiene: nessun cambio di `PCODE_VERSIONE`
(come `PURE`). Un `.pcd` compilato da costanti-classe (stesso giorno, mai pubblicato) ha
`VAR_STORE`/`CONST` nel corpo della classe e continua a girare con la semantica di allora.
`verify`: riga in `effetto()` come le altre scritture per nome (opaca).

## Risks / Trade-offs

- [`C.x` vale `nil` per una `const`] → È la regola degli attributi `var`; documentato nella spec.
- [`STORE_INIT` in p-code scritto a mano] → D2: limitato all'istanza del metodo corrente.
