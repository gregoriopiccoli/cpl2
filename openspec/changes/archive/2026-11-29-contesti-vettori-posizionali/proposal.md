# Proposal

## Why

`purelexical.cpl` (sezioni 12 e 15) ha stabilito che con la regola lessicale ogni nome
sa dove va cercato e, per locali e modulo, anche in quale POSIZIONE: i contenitori possono
passare da mappe nome -> valore a vettori posizionali. Oggi `contextObj` tiene due hash map
(`objs` e `types`, chiave = nome internato) e ogni chiamata di funzione le riempie con
inserimenti; nessun pcode puo' indirizzare un nome per posizione. Questo change e' il primo
passo, quello che non cambia il p-code: dare ai contenitori la forma posizionale su cui poi
si appoggeranno `LOAD_LOCAL n`, `LOAD_MODULE n` e l'inline cache di `LOADX`.

## What Changes

- `contextObj` sostituisce le due mappe con:
  - `vector<obj*> valori` — il valore di ogni nome, per posizione
  - `vector<obj*> tipi` — il tipo dichiarato di ogni nome, per posizione (stesso indice)
  - `map<int,int> posizioni` — nome internato -> posizione nei due vettori
- Le posizioni si assegnano in ordine di dichiarazione, crescono solo in coda e non si
  spostano mai per tutta la vita del contenitore (anche quando IMPORT aggiunge il simbolo di
  un modulo, o un'istanza materializza un campo pigramente).
- Tutte le operazioni esistenti (`add`, `load`, `loadDirect`, `store`, `isLocal`, risalita
  del `superlevel`, check di tipo, promozione int -> float, `trace` del GC, `reclaim` dei
  frame riciclati) mantengono la semantica attuale; si aggiungono gli accessi per posizione
  (`posizioneDi(nome)`, `slot(n)`, `setSlot(n,v)`, `tipoSlot(n)`) che i pcode futuri useranno.
- Le sottoclassi che leggono direttamente le mappe (`builtInContainer`, `procParm`,
  `procVars`/`funcVars`/`methVars`/`methFuncVars`, `classObj` con `expandBaseClasses` e
  `checkImplementClasses`, `instanceObj`) passano alla nuova rappresentazione.
- La stampa del contenuto di un contenitore (`print()` di container e istanze) elenca i nomi
  in ordine di dichiarazione invece che nell'ordine della hash map: e' l'unico effetto
  osservabile.
- Nessun nuovo pcode, nessuna modifica a grammatica, compilatore o formato `.pcd`.

Fuori da questo change (passi successivi gia' descritti in `purelexical.cpl`):
- layout condiviso per funzione/classe/modulo (`struct layout`, sezione 15.1): qui ogni
  contenitore ha ancora la sua mappa;
- pcode posizionali `LOAD_LOCAL`/`LOAD_MODULE` e inline cache in `LOADX`/`STOREX`;
- sentinella `theUninit` per le variabili dichiarate e non inizializzate;
- tabella di sostituzione dei tipi per `redef`.

## Capabilities

### New Capabilities
- `interpreter-contexts`: come i contenitori di nomi dell'interprete (moduli, frame di
  proc/func/metodi, classi, istanze, builtin) dichiarano, trovano, assegnano ed elencano i
  nomi, e la stabilita' delle posizioni assegnate ai nomi.

### Modified Capabilities
(nessuna: type checking, moduli e pcode mantengono i requisiti attuali)

## Impact

- `interpreter.cpp`: `contextObj` e tutte le sottoclassi elencate sopra; nessun'altra parte
  dell'interprete legge `objs`/`types` direttamente (i pcode passano da `add`/`load`/`store`/
  `isLocal`).
- `gc.cpp`: nessuna modifica, ma `trace()` dei contesti scorre due vettori invece di due mappe.
- Prestazioni: da misurare con `./interpreter -b fib.pcd` prima e dopo; non ci si aspetta
  ancora il guadagno pieno (i pcode cercano ancora per nome), ma non deve peggiorare in modo
  sensibile.
- Test: `./runtest` deve restare tutto verde; si aggiunge un test che stampa un'istanza.
- `AGENTS.md`: nessuna sezione descrive la struttura interna dei contesti; si aggiunge una
  riga in "Wiring".
