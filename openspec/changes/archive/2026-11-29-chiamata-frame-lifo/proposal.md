# Proposal

## Why

Dopo gli accessi posizionali, `fib(32)` e' rimasto fermo intorno a 1,05 s: il costo e' nella
chiamata, non nella ricerca dei nomi. Un profilo (`valgrind --tool=callgrind` su `fib(22)`,
istruzioni eseguite, quota esclusiva o inclusiva) lo divide cosi':

| voce | quota |
|---|---|
| `funcObj::mkVars` (riciclatore + `stdGC().addRecycled`) | ~11% incl. |
| `procParm::initParms` (per parametro: `dichiaraParametro`, `adattaTipo`, `checkTipo`) | ~10% incl. |
| `GC::add`, `GC::collect`, `GC::get` (in buona parte i frame che rientrano nel GC a ogni chiamata e vengono spazzati al ritorno) | ~7% |
| `prepara` (`assign` dei due vettori) | ~5% |
| `funcVars::store_result` (`adattaTipo` + `checkTipo`) | ~5% incl. |
| `funcVars::reclaim` e distruttore del riciclatore | ~3% |

Oggi ogni frame di chiamata e' un oggetto del GC: al ritorno viene sbloccato, il GC lo trova
irraggiungibile alla prossima raccolta, lo passa al riciclatore, e la chiamata successiva lo
ri-registra nel GC. Le chiamate sono pero' rigorosamente annidate e nessun oggetto tiene un
frame dopo il ritorno (non ci sono closure): i frame si possono gestire come una pila.

## What Changes

- **Frame a pila (LIFO) fuori dal ciclo del GC**: per ogni tipo di frame (`procVars`,
  `funcVars`, `methVars`, `methFuncVars`) una pila di frame bloccati una volta per sempre. La
  chiamata prende il frame alla profondita' corrente (lo crea solo la prima volta che si
  raggiunge quella profondita') e al ritorno lo svuota e lo restituisce, anche se la chiamata
  termina con un'eccezione. Niente piu' `lock`/`unlock`, registrazione nel GC, raccolta dei
  frame morti e riciclatore per i frame. I frame inattivi sono vuoti, quindi non tengono
  vivo nulla.
- **Parametri e risultato senza lavoro inutile**: alla definizione della funzione si calcola,
  per ogni parametro e per il tipo del risultato, se un valore puo' essere adattato (int ->
  float); se no, `adattaTipo` non viene chiamata. Il controllo di tipo resta, ma la verifica
  dell'opzione `--typecheck` diventa una funzione inline che non costa una chiamata.
- **Comportamento invariato**: stessi risultati, stessi errori. Alla fine del programma i frame
  della pila vengono sbloccati prima del rapporto del GC, che quindi non li elenca tra gli
  oggetti ancora bloccati.

Fuori da questo change: chiamate senza ricorsione di `run()` (un solo ciclo con una pila di
ritorni), pila dei valori senza `push_back`, oggetti `int` senza allocazione: sono le voci
successive del profilo, ma cambiano molto di piu' l'interprete.

## Capabilities

### New Capabilities
(nessuna)

### Modified Capabilities
- `interpreter-contexts`: si aggiunge il requisito sul ciclo di vita del frame di una chiamata
  (riusato in ordine di annidamento, vuoto quando inattivo, mai tenuto oltre il ritorno, non
  elencato come bloccato alla fine).

## Impact

- `interpreter.cpp`: `procObj::call`, `mkVars` dei quattro frame, `reclaim`/`recycle` dei
  frame e i loro riciclatori (tolti), `procParm` (flag di adattamento per parametro),
  `funcVars::store_result`, `contextObj::checkTipo`/`dichiaraSlot`, `releaseSysObjs`.
- Nessuna modifica a compilatore, pcode, formato `.pcd`.
- `--gc`: i conteggi del GC cambiano (molti meno oggetti allocati e liberati); il rapporto
  finale degli oggetti bloccati resta vuoto.
- Test: `./runtest` verde; test nuovo con ricorsione profonda, chiamate alternate di proc,
  func e metodi, default dei parametri che chiamano altre funzioni.
- Prestazioni: `fib(32)`, benchmark a oggetti e ad accessi ripetuti, prima e dopo.
- `AGENTS.md`: il vincolo "nessun frame sopravvive alla sua chiamata" diventa strutturale
  (le closure dovranno cambiare questo meccanismo).
