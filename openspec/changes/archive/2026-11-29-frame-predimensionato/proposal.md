# Proposal

## Why

Dopo `contesti-vettori-posizionali` e `pcode-load-store-local` i locali si leggono per
posizione, ma ogni chiamata costruisce ancora il proprio frame da zero: per ogni parametro e
per ogni `var` un inserimento nella mappa nome -> posizione del frame e tre `push_back`. In
una funzione piccola e molto chiamata (`fib`) e' il costo dominante rimasto, e
`purelexical.cpl` 15.1 lo indica come il passo con il guadagno maggiore: la mappa e i nomi
non appartengono alla singola chiamata ma alla FORMA della funzione, uguale per ogni chiamata.

## What Changes

- Ogni func/proc/metodo ha un **layout condiviso**: i nomi del suo frame (parametri, poi i
  `var` del corpo nell'ordine del testo) con la loro posizione. Si costruisce una volta sola,
  quando la funzione viene definita, leggendo il p-code del corpo (che l'interprete gia'
  scorre per saltarlo): nessuna modifica al compilatore ne' al formato `.pcd`.
- A ogni chiamata il frame nasce **gia' dimensionato** sul layout: i vettori dei valori e dei
  tipi hanno subito tutti gli slot, e nessun nome viene inserito in una mappa. Il frame punta
  al layout della funzione invece di avere una mappa propria.
- Uno slot del layout non ancora dichiarato a runtime (parametro non ancora inizializzato
  durante i default, `var` non ancora eseguito, `var` in un ramo non eseguito) contiene una
  sentinella interna e **resta invisibile come oggi**: la ricerca per nome prosegue nel
  `superlevel`, `isLocal` e' falso, il `for` lo rifiuta come non dichiarato, un secondo `var`
  dello stesso nome e' ancora `name already in context`. Il comportamento osservabile non
  cambia (nessun hoisting visibile).
- Le posizioni dei frame diventano quelle del layout (ordine del testo), non piu' l'ordine di
  esecuzione: coincidono sempre con quelle calcolate dal compilatore, quindi
  `LOAD_LOCAL`/`STORE_LOCAL` prendono la via veloce anche dopo un `var` in un ramo non
  eseguito. Il controllo nome-in-posizione resta (costa un confronto e protegge il p-code
  scritto a mano o compilato diversamente).
- Se a runtime un frame riceve un nome che il layout non conosce (non succede con il p-code
  del compilatore), il frame passa a una copia privata del layout e lo aggiunge in coda:
  piu' lento, mai sbagliato.
- Moduli, classi, istanze, builtin e il contesto dei parametri restano con la mappa propria.

Fuori da questo change: layout condiviso per istanze (per classe) e moduli, errore "variabile
non ancora inizializzata" in lettura (`purelexical.cpl` 7: e' una decisione di linguaggio, la
sentinella introdotta qui la rende possibile), rimozione del controllo nome-in-posizione.

## Capabilities

### New Capabilities
(nessuna)

### Modified Capabilities
- `interpreter-contexts`: le posizioni dei nomi di un frame seguono il layout della funzione
  (ordine del testo) invece dell'ordine di ingresso; un frame riciclato riparte dimensionato
  sul layout della funzione chiamata; si aggiunge il requisito sugli slot non ancora
  dichiarati, invisibili come oggi.

## Impact

- `interpreter.cpp`: `contextObj` (layout proprio o condiviso, sentinella, preparazione del
  frame), `procObj`/`funcObj` e le copie nei metodi (`methObj`, `methFuncObj`,
  `unboundMethObj`, `unboundMethFuncObj`) per il layout, `makeProcOrFunc` (costruzione),
  `mkVars`/`recycle`/`reclaim` dei quattro frame, `initParms`.
- Nessuna modifica a `parser.c`, `cpl2.gram`, `pcodes.*`, `asm.c`, formato `.pcd`.
- Prestazioni: `fib(32)` prima e dopo; e' qui che ci si aspetta il guadagno grosso.
- Test: `./runtest` invariato; un test nuovo per gli slot non ancora dichiarati (lettura prima
  del `var` che trova il nome esterno, `var` in un ciclo ancora rifiutato, `for` su un nome
  non ancora dichiarato).
- `AGENTS.md`: sezione "Wiring" sui contesti.
