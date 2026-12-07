# Proposta: la stampa di un'istanza non elenca i valori

## Why

`? p` su un'istanza stampa `<instance of m.P> (,int x (1),str nome (a),int z (3))`: la lista dei
campi materializzati, con tipo e valore, era un aiuto di debug (serviva a vedere il layout
posizionale e la materializzazione pigra) ed e' finita nella rappresentazione ufficiale del valore.
Espone un dettaglio interno (quali membri sono gia' stati toccati, i metodi legati), ha una virgola
iniziale spuria, rende lunghi e fragili i messaggi d'errore di tipo che citano il valore e lega i
`.out` dei test all'ordine di materializzazione.

## What Changes

- **BREAKING** `print()` di un'istanza diventa `<instance of <modulo>.<Classe>>`, senza la lista
  fra parentesi; vale per `?`, per `this` stampato in un metodo e per ogni messaggio che stampa il
  valore (`y: il valore <instance of class_types.A> non e' compatibile con il tipo <class
  class_types.D>`).
- La stampa del contenitore generico (`container ...`) non cambia.
- I test che usavano la stampa per verificare valori, ordine del layout o inizializzatori leggono i
  campi esplicitamente (`p.x`, `p.nome`, ...); gli `.out` che contengono la vecchia forma si
  aggiornano.
- Le spec che descrivono la stampa con la lista e AGENTS.md si allineano.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `interpreter-contexts`: l'istanza non si stampa piu' con i campi; l'ordine del layout si osserva
  leggendo i campi, non dalla stampa.
- `class-special-methods`: cade la clausola "Init non compare fra i membri stampati", la stampa di
  un'istanza costruita con `Init` e' la forma breve.
- `this-keyword`: lo scenario di `? this` cita la forma breve.

## Impact

- `interpreter.cpp`: `instanceObj::print()` (una riga).
- Fixture: `test/istanza_print`, `test/istanza_layout`, `test/attributi_init`,
  `test/metodi_speciali`, `test/this_kw`, `test/class_types` (`.cpl` e/o `.out`), commento di
  `test/class_types_err.cpl`.
- `AGENTS.md`: le frasi sulla stampa delle istanze (Wiring: contesti, istanze, metodi speciali,
  inizializzatori).
- Nessun effetto su p-code, compilatore, prestazioni.
