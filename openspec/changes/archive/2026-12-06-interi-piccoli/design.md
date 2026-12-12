## Context

Vedi proposal.md - Why. Stato attuale:

- `intObj` (`basetypes.h`) e' un `GCObject`: il costruttore lo registra con `GC::add()`, che puo'
  far partire una `collect()` prima di inserirlo. Uno sweep che lo trova irraggiungibile chiama
  `intObj::reclaim()`, che lo mette in `theIntRecycler` invece di cancellarlo.
- Il riciclo e' scritto a mano in `intObj::plus`, `minus`, `uminus` (`basetypes.cpp`) e in
  `nuovoInt` (`interpreter.cpp`, statico, usato solo da `arrayIter`). `basetypes.cpp` e' incluso
  da `interpreter.cpp` prima di quella definizione, quindi l'aritmetica non lo vede.
- Gli oggetti di sistema sono globali `lockgc_ptr` (`theNil`, `theIntType`, `theIntSonda`, ...),
  azzerati in `releaseSysObjs()`. Dopo `releaseSysObjs()` e `collectFull()`, `main` stampa il report
  del GC se resta **qualunque** oggetto, anche senza `--gc`: un oggetto bloccato dimenticato
  cambierebbe l'output di ogni programma.

## Goals / Non-Goals

**Goals:**
- Un solo punto che crea un intero, con tabella, riciclo e `new` in quest'ordine.
- Nessun costo misurabile per gli interi fuori dalla tabella (`cnt10000000`).

**Non-Goals:**
- Cambiare il riciclo o il GC (soglie, pacer).
- Tabelle per altri tipi (float, stringhe, bool sono gia' singoli).
- Toccare i "C++ equivalenti" di `-t` o la sonda `theIntSonda`.

## Decisions

**D1. `nuovoInt` inline in `basetypes.h`, tabella e riciclo in `basetypes.cpp`.** E' chiamato
dall'aritmetica nel percorso caldo: deve potersi espandere in `plus`. Alternativa scartata: lasciarlo
in `interpreter.cpp` e spostare l'aritmetica, che rompe la divisione per file.

**D2. Intervallo da -1 a 20, un solo confronto.** `(unsigned)v+1u <= 21u`: l'aritmetica senza segno
non va in overflow con `v = INT_MAX` (con `v+1` in `int` sarebbe comportamento indefinito) e copre
anche i negativi. -1 e' frequente (`At`/`RAt` senza occorrenza, passo di `downto`, `case -1`).
I limiti sono due costanti con nome, cosi' una misura con un altro intervallo cambia una riga.

**D3. Tabella di `lockgc_ptr<intObj>` riempita all'avvio, rilasciata in `releaseSysObjs`.** Come le
altre sentinelle globali: bloccati, quindi mai spazzati ne' riciclati durante l'esecuzione; i
`-b`/`-t` che svuotano la cache dei moduli non la toccano. Il riempimento avviene nell'inizializzazione
statica dello stesso file (stdGC() e' un singleton creato al primo uso, come per `theIntSonda`).
Dopo `releaseSysObjs` la tabella non deve piu' essere usata: e' l'ultimo passo di `main`.
Alternativa scartata: oggetti statici fuori dal GC, che pero' sono `GCObject` e si registrano da
soli nel costruttore.

**D4. Tutti i `new intObj` passano da `nuovoInt`, tranne la sonda e `-t`.** Anche `INT_CONST`
(al caricamento: una costante piccola diventa l'oggetto della tabella, bloccato una volta di piu'
dal suo `lockgc_ptr`) e i built-in (`RETURN_INT`, `defaultBuiltin`). `mult`, `div`, `idiv`, `mod`
guadagnano il riciclo che oggi non hanno.

## Risks / Trade-offs

- [Un confronto in piu' per ogni intero fuori tabella] → misurato su `cnt` con callgrind; se si vede,
  il confronto va dopo il test del riciclo (ma allora la tabella si usa solo a riciclo vuoto: da
  evitare se non serve).
- [Codice che un giorno modifichi `value` di un intero esistente] → romperebbe tutti i valori
  condivisi (gia' oggi `INT_CONST`); una riga in `AGENTS.md` e un commento su `intObj` lo vietano.
- [Report del GC su stdout se la tabella non e' rilasciata] → `releaseSysObjs`, verificato con
  `./runtest` (ogni `.out` cambierebbe) e con `--gc` senza oggetti bloccati in fondo.
