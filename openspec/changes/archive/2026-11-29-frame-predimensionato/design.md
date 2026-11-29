# Design

## Context

Vedi proposal.md per il perche'. Stato attuale in `interpreter.cpp`:

- `contextObj` ha quattro membri privati: `valori`, `tipi`, `nomi` e `posizioni` (mappa nome
  -> posizione), riempiti da `aggiungi()` in ordine di ingresso.
- Una chiamata (`procObj::call`): `mkVars()` prende un frame dal riciclatore del suo tipo
  (`procVars`, `funcVars`, `methVars`, `methFuncVars`) o ne crea uno; `initParms()` vi
  aggiunge i parametri con `vars->add(nome,tipo,valore)` (anche durante la valutazione dei
  default, che gira con il frame come contesto); il corpo vi aggiunge i `var` con
  `pcodeVar`/`pcodeVarStore` -> `add`; al ritorno `reclaim()` fa `svuota()` e rimette il frame
  nel riciclatore. Un frame riciclato puo' servire una funzione diversa.
- La funzione si definisce in `pcodeProc`/`pcodeFunc`: il costruttore di `procObj` esegue la
  lista dei parametri nel contesto `procParm` (posizione j = parametro j), poi
  `makeProcOrFunc` aggiunge il nome al contesto e **scorre il p-code fino a
  `ENDPROC`/`ENDFUNC`/`ABSTRACT`** per saltare il corpo. I corpi non possono contenere altre
  func/proc/class (la grammatica non lo ammette), quindi il primo `END*` e' quello giusto.
- `pcodeVarStore` imposta `code=P_VAR` (non `P_VAR_STORE`): oggi entrambi i pcode di
  dichiarazione rispondono `P_VAR` a `getCode()`.
- `methObj`/`methFuncObj`/`unboundMethObj`/`unboundMethFuncObj` copiano a mano i campi del
  `procObj` originale (`name`, `pc`, `prm`, `ctx`).
- `LOAD_LOCAL`/`STORE_LOCAL` verificano `nomeSlot(pos)==nome` e ripiegano per nome.

## Goals / Non-Goals

**Goals:**
- Nessun inserimento in mappa per parametri e `var` a ogni chiamata.
- Stesso comportamento osservabile di oggi (spec: slot non dichiarati invisibili).
- Nessuna modifica a compilatore, grammatica, pcode o formato `.pcd`.

**Non-Goals:**
- Layout condiviso per istanze e moduli.
- Errore in lettura di una variabile non ancora inizializzata (decisione di linguaggio).
- Togliere il controllo nome-in-posizione di `LOAD_LOCAL`/`STORE_LOCAL`.
- Accesso posizionale in `VAR`/`VAR_STORE` (restano per nome: una ricerca nella mappa
  condivisa, senza inserimento).

## Decisions

### D1. Il layout: struttura semplice, proprio o condiviso

```cpp
struct layout {                                   // la FORMA di un contesto
  ankerl::unordered_dense::map<int,int> posizioni; // nome internato -> posizione
  vector<int> nomi;                                // nome internato per posizione
};
class contextObj : public obj {
  layout proprio;                                  // usato da moduli, classi, istanze, builtin, parametri
  const layout* forma=&proprio;                    // il layout in uso: proprio o quello della funzione
  vector<obj*> valori, tipi;                       // restano per contesto (il tipo di un var si valuta a runtime)
```

I tipi restano nel contesto e non nel layout: il tipo di un `var` e' il risultato di p-code
eseguito a ogni dichiarazione (`ARRAY_TYPE`, `OR_TYPE`, ... possono creare oggetti nuovi) e
`redef` (futuro) lo cambia per frame. Copia e assegnamento di `contextObj` vanno cancellati
(`forma` punterebbe al `proprio` di un altro oggetto).

Alternativa scartata: il layout come `obj` gestito dal GC. Non contiene oggetti, quindi non
ha niente da tracciare; il suo ciclo di vita e' quello della funzione (D3).

### D2. Sentinella `theUninit` per gli slot non dichiarati

Un oggetto globale bloccato, distinto da `theNil` (che e' un valore legittimo: `var int x`
senza inizializzazione vale nil). Lo slot di un frame preparato vale `theUninit` finche' il
parametro o il `var` non lo dichiara. Regole, tutte in `contextObj`:

- `posizioneDi(nome)`: posizione nel layout **solo se dichiarato** (valore != `theUninit`),
  altrimenti -1. Cosi' `loadDirect`, `store`, `isLocal`, `methVars::load/store` e tutto cio'
  che passa per nome vedono lo slot non dichiarato come assente, e la ricerca prosegue nel
  `superlevel` come oggi.
- `aggiungi(nome,tipo,valore)`: se il nome e' nel layout e lo slot e' `theUninit`, lo
  dichiara; se e' gia' dichiarato, `name already in context`; se non e' nel layout, D4.
- `slotDichiarato(pos)`: per `LOAD_LOCAL`/`STORE_LOCAL`, che ora verificano
  `nomeSlot(pos)==nome && valori[pos]!=theUninit`.
- `printNomi()` salta gli slot non dichiarati.

`theUninit` non esce mai su una pila: nessun percorso legge uno slot senza passare da questi
controlli.

### D3. Il layout appartiene alla funzione, il frame ne tiene un puntatore

`procObj` riceve `shared_ptr<layout> forma`, costruito in `makeProcOrFunc` durante la
scansione che gia' salta il corpo: prima i parametri (`prm->nomeSlot(j)`), poi ogni pcode con
`getCode()` `P_VAR` o `P_VAR_STORE` (si controllano tutti e due: il primo copre anche
`pcodeVarStore` per via del codice sbagliato, il secondo resta giusto se un giorno lo si
corregge), saltando i nomi gia' presenti. Le copie (`methObj`, `methFuncObj`, `unbound*`)
copiano lo `shared_ptr`, quindi il layout vive quanto la funzione e le sue copie.

Il frame tiene un `const layout*` semplice: un frame vive solo durante la chiamata, mentre
l'oggetto funzione e' sulla pila dell'interprete; `svuota()` lo riporta a `&proprio`.
Alternativa scartata: `shared_ptr` anche nel frame (un incremento atomico per chiamata, senza
bisogno).

### D4. Nome fuori dal layout: copia privata

Se un frame deve aggiungere un nome che il layout condiviso non ha (p-code scritto a mano o
compilato in modo diverso), `aggiungi` copia il layout in `proprio`, punta `forma` a
`proprio` e aggiunge in coda: posizioni gia' assegnate invariate, chiamata piu' lenta,
risultato giusto. Con il p-code del compilatore non succede.

### D5. Preparazione del frame e parametri posizionali

- `contextObj::prepara(const layout* l)`: `forma=l`, `valori.assign(n,theUninit)`,
  `tipi.assign(n,theNil)`; i vettori riciclati tengono la capacita', quindi a regime nessuna
  allocazione.
- `procObj::call` chiama `vars->prepara(forma.get())` subito dopo `mkVars()`.
- `initParms` dichiara il parametro j con `dichiaraSlot(j,tipo,valore)` (adattamento int ->
  float e check di tipo come `add`, nessuna ricerca): nel layout i parametri sono le prime
  posizioni nello stesso ordine di `procParm`.
- `svuota()` (in `reclaim`): `valori.clear()`, `tipi.clear()`, `proprio` svuotato,
  `forma=&proprio`.

## Risks / Trade-offs

- [Un percorso che legge `valori[pos]` senza controllo restituisce `theUninit`] → tutti gli
  accessi per posizione sono in `contextObj` o nei due pcode locali; ripassarli tutti (task)
  e un test che legge prima del `var`.
- [Indirezione in piu' (`forma->`) per ogni accesso per nome] → un puntatore gia' in cache;
  compensato dall'assenza di inserimenti. Misurare.
- [Funzione definita due volte nello stesso contesto, o funzione ridefinita a runtime] → ogni
  definizione crea un nuovo `procObj` con il suo layout: nessuna condivisione sbagliata.
- [Frame che sopravvive alla chiamata e punta a un layout liberato] → oggi nessun oggetto
  tiene un frame dopo il ritorno (niente closure; `methObj` tiene l'istanza, non il frame);
  quando arriveranno le closure il frame dovra' tenere uno `shared_ptr` (annotato in AGENTS.md).

## Migration Plan

Nessuna: modifica interna dell'interprete, `.pcd` invariati.
