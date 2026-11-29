# Design

## Context

Vedi proposal.md per il perche' e il profilo. Stato attuale in `interpreter.cpp`:

- `procObj::call`: salva `pc`/`prg`/`context`; `vars=mkVars()`; `vars->lock()`;
  `prepara(layout)`; `initParms`; `run()` ricorsivo; risultato sulla pila; ripristino;
  `vars->unlock()`.
- `mkVars()` (virtuale, quattro versioni: `procObj`, `funcObj`, `methObj`, `methFuncObj`):
  prende un frame dal riciclatore del suo tipo (`recycle(...)` + `stdGC().addRecycled(r)`,
  cioe' lo ri-registra nel GC) o ne crea uno nuovo (il costruttore di `GCObject` lo registra).
- Al ritorno il frame e' sbloccato; alla raccolta successiva lo sweep lo trova non marcato e
  chiama `reclaim()`, che lo svuota e lo mette nel riciclatore invece di distruggerlo.
- Nessun oggetto tiene un frame dopo il ritorno: niente closure, func/proc/class non si
  dichiarano dentro un corpo, `methObj` tiene l'istanza e la home (il modulo), non il frame.
  Le chiamate sono annidate anche quando passano per `initParms` (default che chiamano
  funzioni) o per il caricamento di un modulo (un nuovo `interp` dentro `IMPORT`).
- Un errore a runtime (`domain_error`, `out_of_range`) esce da `run()`: oggi in `main` non e'
  catturato e il programma termina, ma `sys::loadModule` cattura e rilancia.
- `procParm::initParms` -> `dichiaraParametro` -> `dichiaraSlot`: `adattaTipo(tipo,valore)`
  (un `dynamic_cast` per ogni tipo diverso da `int`/nessun tipo) e `checkTipo` (una chiamata
  fuori linea che per prima cosa guarda `tipocheckOpzione`).
- `funcVars::store_result`: stessa coppia `adattaTipo` + `checkTipo`.
- `releaseSysObjs()` azzera gli oggetti globali prima del rapporto finale del GC (`--gc`), che
  elenca gli oggetti ancora bloccati.

## Goals / Non-Goals

**Goals:**
- Una chiamata non registra ne' sblocca oggetti nel GC per il suo frame.
- Parametri e risultato senza `adattaTipo` quando il tipo non puo' adattare nulla.
- Stesso comportamento osservabile, compresi gli errori e il rapporto `--gc` senza frame bloccati.

**Non-Goals:**
- `run()` non ricorsivo, pila dei valori, `int` senza allocazione.
- Closure o frame catturabili (oggi non esistono).

## Decisions

### D1. Una pila di frame per tipo, bloccati per sempre

```cpp
template <class T> class pilaFrame {
  vector<T*> frame;   // frame creati, uno per profondita' raggiunta, tutti bloccati
  size_t usati=0;     // quelli in uso: frame[0..usati)
public:
  template <class... A> T* prendi(A... a);  // riusa frame[usati] (recycle(a...)) o new T(a...) + lock
  void rilascia(T* f);                     // assert(f==frame[usati-1]); f->svuota frame; usati--
  void liberaTutti();                      // a fine programma: unlock, il GC li distrugge
};
```

Una pila per ciascuno dei quattro tipi (al posto dei quattro `recycler`). I frame restano
registrati e bloccati: il GC li traccia come radici, ma sono vuoti quando inattivi (pochi,
quanti la profondita' massima raggiunta per tipo), e non passano mai per lo sweep. Ogni
`procVars` riceve un metodo virtuale `rilascia()` che restituisce il frame alla pila del suo
tipo; `mkVars()` diventa `prendi(...)`.

Alternativa scartata: un'unica pila di frame generici (un solo tipo con un flag per metodo e
risultato). Toglierebbe anche la chiamata virtuale a `mkVars`, ma cambia la gerarchia dei
frame da cui dipendono `methVars::load/store`, `frameDiMetodo`, `store_result`: troppo per un
passo solo.

### D2. Rilascio garantito anche con le eccezioni

`procObj::call` usa una guardia RAII: alla distruzione (ritorno normale o eccezione) ripristina
`pc`/`prg`/`context`/`stop` e rilascia il frame. Cosi' la pila resta coerente anche quando
un errore attraversa `sys::loadModule` (che cattura e rilancia) o quando, in futuro,
`try`/`catch` del linguaggio sara' implementato. Il ripristino dello stato dell'interprete
nella guardia cambia un comportamento solo in caso di eccezione, dove oggi lo stato resta
quello della chiamata interrotta (nessun codice lo legge, perche' l'eccezione termina il
programma).

### D3. Svuotare al rilascio, non al riuso

`rilascia` svuota subito il frame (`svuota()`, istanza e risultato a `nullptr`), cosi' un
frame inattivo non tiene in vita valori fino alla chiamata successiva alla stessa profondita'.
Il costo e' lo stesso di oggi (`reclaim` faceva gli stessi `clear`), spostato dal GC alla
chiamata.

### D4. Adattamento precalcolato

Alla definizione della funzione (`makeProcOrFunc`), per ogni parametro e per il tipo del
risultato di una func: `adattabile = (adattaTipo(tipo, sondaInt) != sondaInt)`, con
`sondaInt` un `intObj` globale bloccato. `adattaTipo` cambia solo valori `int` e solo in base
al tipo, quindi se non adatta la sonda non adatta nulla. `dichiaraSlot`/`store_result`
ricevono il flag e chiamano `adattaTipo` solo se vero. `checkTipo` diventa una funzione inline
che controlla `tipocheckOpzione` e chiama la parte lenta (fuori linea) solo se serve.

## Risks / Trade-offs

- [Un oggetto futuro che tiene un frame oltre il ritorno (closure)] → il frame verrebbe
  riusato sotto di lui. Annotato in AGENTS.md: le closure dovranno copiare il frame o
  sottrarlo alla pila.
- [Frame bloccati come radici del GC] → la marcatura li visita a ogni raccolta; sono vuoti e
  pochi (profondita' massima per tipo).
- [Conteggi di `--gc` diversi] → sono statistiche, non output del programma; nessun `.out` li
  contiene.

## Migration Plan

Nessuna: modifica interna dell'interprete.
