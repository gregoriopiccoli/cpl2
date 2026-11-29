# Design

## Context

Vedi proposal.md per il perche'. Stato attuale in `interpreter.cpp`:

- `contextObj` ha `layout proprio`, `const layout* forma`, `valori`, `tipi`; `prepara(l)`
  dimensiona i vettori sul layout `l` con `theUninit`; `posizioneDi` ignora gli slot
  `theUninit`; `aggiungi` dichiara uno slot del layout o aggiunge in coda (copia privata se il
  layout e' condiviso, `layoutModificabile`).
- `classObj` usa il layout proprio: `CLASS` crea la classe, il corpo vi aggiunge campi e
  metodi in ordine, `ENDCLASS` chiama `expandBaseClasses`, che aggiunge in coda i nomi
  ereditati non gia' presenti (base dopo base, ognuna nell'ordine delle sue posizioni). Dopo
  `ENDCLASS` nessun percorso aggiunge nomi a una classe.
- `instanceObj(classObj* c)` parte con un layout proprio vuoto. `loadDirect(nome)`: cerca
  nell'istanza; se manca, cerca nella classe; se c'e', crea il valore da mettere
  nell'istanza (un `methObj`/`methFuncObj` legato all'istanza per i metodi, il valore della
  classe per i campi) e lo aggiunge in coda con il tipo della classe. `storeDirect` fa lo
  stesso senza legare i metodi, poi `storeSlot`. `print` usa `printNomi`.
- Nel corpo di una classe i nomi si cercano con `classObj::load`, che non risale al modulo:
  il nome della classe non e' visibile, quindi un'istanza non puo' nascere prima di `ENDCLASS`.
- Un'istanza tiene `theClass` (tracciato dal GC), quindi la classe vive almeno quanto
  l'istanza.

## Goals / Non-Goals

**Goals:**
- Nessuna mappa per istanza: le posizioni sono quelle della classe.
- Materializzazione al primo accesso con una sola ricerca per nome (nel layout della classe).
- Comportamento invariato salvo l'ordine di stampa (spec).

**Non-Goals:**
- Inline cache di `LOADX`/`STOREX` (prossimo change: qui si rende possibile).
- Materializzare i campi alla creazione: cambierebbe la stampa (tutti i campi presenti) e
  costerebbe un `methObj` per ogni metodo a ogni istanza.
- Layout dei moduli.

## Decisions

### D1. L'istanza punta al layout proprio della classe

`contextObj` espone `const layout* layoutProprio() const {return &proprio;}`. Il costruttore
di `instanceObj` chiama `prepara(c->layoutProprio())`: `forma` punta al layout della classe,
`valori`/`tipi` hanno tutti gli slot a `theUninit`/`theNil`.

Puntatore semplice, non `shared_ptr`: il layout e' un membro della classe e l'istanza tiene
viva la classe tramite `theClass`. Alternativa scartata: copiare il layout nell'istanza (e'
proprio la mappa per istanza che si vuole togliere).

### D2. Materializzazione per posizione

`instanceObj::loadDirect(nome)`:
1. `pos = forma->posizioni.find(nome)` (una sola ricerca, nel layout della classe);
   assente -> `nullptr` (non e' un nome dell'istanza, come oggi);
2. slot gia' materializzato -> il valore;
3. altrimenti valore da `theClass->slot(pos)` (legato all'istanza se e' un metodo) e tipo da
   `theClass->tipoSlot(pos)`, scritti nello slot `pos` dell'istanza.

`storeDirect` uguale senza legare i metodi, poi `storeSlot(pos,valore)` (adattamento e check
di tipo come oggi). Le posizioni dell'istanza e della classe coincidono perche' l'istanza usa
il layout della classe: niente seconda ricerca. Serve a `contextObj` un metodo
`materializza(pos,tipo,valore)` (slot `theUninit` -> dichiarato, senza check: oggi la
materializzazione non controlla il tipo) e uno che restituisca la posizione nel layout anche
per gli slot non dichiarati (`posizioneNelLayout`).

### D3. Limiti dei vettori

`posizioneDi`, `slotDichiarato`, `aggiungi` e `materializza` confrontano la posizione con
`valori.size()`: se il layout e' piu' lungo dei vettori (layout cresciuto dopo la creazione
dell'istanza) i vettori si estendono con `theUninit`/`theNil` prima di scrivere, e in lettura
lo slot mancante conta come non dichiarato. Oggi non succede da sorgente (Context), ma un
controllo costa un confronto e toglie un accesso fuori dai limiti possibile con p-code
scritto a mano. Per i frame non cambia niente: il loro layout non cresce.

### D4. Un nome nuovo in un'istanza

Oggi un'istanza non riceve nomi fuori dalla classe (`storeDirect` restituisce `false` e
`store` da' errore). Se capitasse comunque (`add` diretto), `aggiungi` passa da
`layoutModificabile`, che copia il layout della classe nell'istanza: l'istanza diventa piu'
lenta, la classe e le altre istanze non vedono il nome.

## Risks / Trade-offs

- [La stampa di un'istanza cambia ordine] → e' il solo effetto visibile, dichiarato nella
  spec; si aggiorna `test/istanza_print.out` e si aggiunge un caso con ereditarieta'.
- [Un'istanza ha subito tanti slot quanti nomi della classe, metodi compresi] → un vettore di
  puntatori invece di una hash map che cresce: meno memoria gia' dalla seconda
  materializzazione.
- [`expandBaseClasses` dopo che un'istanza esiste] → impossibile da sorgente; coperto da D3.

## Migration Plan

Nessuna: modifica interna dell'interprete, `.pcd` invariati.
