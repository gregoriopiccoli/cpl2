# Design

## Context

Vedi proposal.md per il perche'; i riferimenti di progetto sono `purelexical.cpl` sezioni
12 (da mappe ad array posizionali), 13.4 (posizioni stabili, IMPORT cresce in coda) e 15
(nuova struttura dei contesti).

Stato attuale in `interpreter.cpp`:

```cpp
class contextObj : public obj {
protected:
  contextObj* superlevel;
  ankerl::unordered_dense::map<int,obj*> objs;    // nome internato -> valore
  ankerl::unordered_dense::map<int,obj*> types;   // nome internato -> tipo dichiarato
```

Chi tocca le mappe direttamente, oltre a `contextObj` stesso:
- `builtInContainer::load/store`
- `procParm` (`tipoDi`, `print`, `initParms` con `types[p]`) e il suo `prmOrder`
- `reclaim()` di `procVars`, `funcVars`, `methVars`, `methFuncVars` (`objs.clear(); types.clear();`)
- `classObj::loadDirect`, `expandBaseClasses`, `checkImplementClasses` (iterano `d->objs`)
- `instanceObj::loadDirect/storeDirect/print` (materializzazione pigra: `objs[intern]=...`,
  `types[intern]=theClass->types[...]`)
- `print()` di `contextObj`, `moduleObj` (commentato), `instanceObj`

Tutti i pcode (`VAR`, `VAR_STORE`, `PARM`, `IMPORT`, `LOAD`, `STORE`, `FOR_*`, `FOREACH_*`, ...)
passano gia' da `add`/`load`/`store`/`isLocal`: non vanno toccati.

## Goals / Non-Goals

**Goals:**
- `contextObj` con `valori` e `tipi` posizionali piu' la mappa nome -> posizione.
- Nessuna sottoclasse legge piu' la rappresentazione interna: passa da metodi di `contextObj`.
- API per posizione pronta per i pcode posizionali del change successivo.
- Comportamento invariato salvo l'ordine di stampa (vedi spec).

**Non-Goals:**
- Layout condiviso tra frame della stessa funzione / istanze della stessa classe (15.1).
- Nuovi pcode, modifiche al compilatore o al formato `.pcd`.
- Layout fisso delle istanze (oggi pigre: ogni istanza materializza i campi al primo accesso).
- `theUninit`, `redef`, inline cache.

## Decisions

### D1. Tre vettori paralleli + mappa, tutti nel contenitore

```cpp
class contextObj : public obj {
protected:
  contextObj* superlevel;
  std::vector<obj*> valori;                         // valore per posizione
  std::vector<obj*> tipi;                           // tipo dichiarato per posizione
  std::vector<int>  nomi;                           // nome internato per posizione
  ankerl::unordered_dense::map<int,int> posizioni;  // nome internato -> posizione
```

Ai due vettori richiesti (valori, tipi) si aggiunge `nomi`, la mappa inversa
posizione -> nome. Serve a `print()`, a `expandBaseClasses`/`checkImplementClasses` (che
iterano i nomi della classe base) e a `procParm` (sostituisce `prmOrder`), e soprattutto
rende l'iterazione deterministica in ordine di posizione.
Alternativa scartata: iterare `posizioni` e ordinare per posizione ogni volta — costo e
codice in piu' in ogni punto che itera, per risparmiare 4 byte per nome.

La mappa resta per contenitore (non condivisa): e' quanto basta per avere le posizioni; la
condivisione in un `layout` per funzione/classe/modulo e' il passo successivo e non cambia
l'API introdotta qui.
Alternativa considerata: ricerca lineare in `nomi` per i contenitori piccoli (i frame hanno
quasi sempre < 8 nomi) invece della hash map. Si rimanda: va misurata, e diventa irrilevante
quando i locali saranno letti per posizione.

### D2. API interna di `contextObj`

```cpp
int   posizioneDi(int intern) const;   // -1 se il nome non e' a questo livello
int   aggiungi(int intern,obj* tipo,obj* valore); // in coda, ritorna la posizione; errore se c'e' gia'
obj*  slot(int pos) const;      void setSlot(int pos,obj* v);  // senza check
obj*  tipoSlot(int pos) const;  int nomeSlot(int pos) const;
int   dimensione() const;
void  svuota();                 // per reclaim: clear() dei tre vettori e della mappa
```

`add`, `loadDirect`, `store`, `isLocal` si riscrivono sopra questi; `store` per nome diventa
`posizioneDi` + `adattaTipo` + `checkTipo` + `setSlot`. Nessuno conserva puntatori o
riferimenti dentro i vettori: solo posizioni, cosi' una riallocazione (IMPORT, materializzazione
di un campo) non invalida nulla.

### D3. Tipo assente = `theNil`

Oggi un nome senza voce in `types` non viene controllato; in pratica ogni inserimento mette
anche il tipo. Con i vettori paralleli il tipo c'e' sempre: un nome non tipizzato ha
`theNil`, che `tipoCompatibile` e `adattaTipo` gia' trattano come "any". Il GC traccia
`tipi` come prima tracciava `types`.

### D4. `procParm` senza `prmOrder`

Il contesto dei parametri contiene solo i parametri, dichiarati in ordine: la posizione j e'
il parametro j. `prmOrder` sparisce, `initParms` usa `nomeSlot(j)`/`tipoSlot(j)`, i
costruttori di `procType`/`funcType` (righe ~2341-2349) scorrono le posizioni. `defExp` resta
una mappa per nome (oppure diventa un vettore per posizione: scelta locale, indifferente).

### D5. Istanze: restano pigre, posizioni in ordine di materializzazione

`instanceObj::loadDirect/storeDirect` materializzano il campo con `aggiungi(...)` copiando
valore/tipo dalla classe. Due istanze della stessa classe possono quindi avere lo stesso
campo in posizioni diverse: accettabile in questo change (nessuno accede ancora per
posizione), ma e' il punto da cambiare prima dell'inline cache sui membri (12.4/13.3), che
richiede un layout per classe.

### D6. Classi: ereditati in coda, in ordine

`expandBaseClasses` scorre le posizioni di ogni base in ordine e aggiunge in coda i nomi
nuovi: i propri prima, poi quelli di ogni base nell'ordine delle basi. E' gia' il layout a
prefisso rovesciato rispetto a 12.3 (propri prima): non e' un impegno, nessuno vi accede per
posizione; `origini` resta mappa per nome.

## Risks / Trade-offs

- [Prestazioni di `fib`: ogni `add` fa push_back su tre vettori + un insert in mappa, invece
  di due insert] → misurare `./interpreter -b fib.pcd` prima e dopo; i vettori riciclati
  tengono la capacita' (`clear()` non libera), quindi a regime niente allocazioni.
- [Stampa diversa di container/istanze] → nessun `.out` attuale stampa un'istanza o un
  container con contenuto (`<module q1>` non elenca i nomi); si aggiunge un test che fissa il
  nuovo ordine.
- [Sottoclassi che dimenticano un vettore (es. `reclaim` che pulisce solo la mappa)] →
  un solo metodo `svuota()`, membri `private` dove possibile, cosi' le sottoclassi non possono
  toccarli.
- [Messaggi di errore di `expandBaseClasses` che dipendevano dall'ordine della hash map] →
  diventano deterministici; nessun test li fissa oggi.

## Migration Plan

Change interno all'interprete: nessuna migrazione di `.pcd`. Rollback = revert del commit.
