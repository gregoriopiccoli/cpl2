# Design

## Context

Vedi proposal.md per il perche'. Stato attuale:

- `pcodeLoadX::exec`: `stack[sp]=stack[sp]->load(value)`; `pcodeStoreX::exec`:
  `cnt->store(value,val)`, il valore resta in cima. `value` e' il nome internato
  (`interningpcode`). Entrambi sono fuori da `pcodejump[]` (passano da `default_pcode`).
  `exec` e' `const`; ogni pcode e' un oggetto creato una volta da `makePCode`, quindi un
  campo nel pcode e' una cache per riga.
- Chi risponde a `load`/`store`:
  - `contextObj` (moduli, frame, `procParm`): `loadDirect` (slot dichiarato) o `superlevel`;
    `store`: `storeSlot` (adattamento + check) o `superlevel`;
  - `instanceObj`: `loadDirect` per posizione nel layout della classe, materializzazione al
    primo accesso, errore se il nome non e' della classe; `store` -> `storeDirect` ->
    `storeSlot`;
  - `classObj`: `loadDirect` avvolge i metodi in `unboundMethObj`/`unboundMethFuncObj`
    (il valore restituito NON e' lo slot);
  - `builtInContainer`: `store` usa `setSlot` senza check di tipo;
  - gli altri `obj` (int, str, array, ...): `load`/`store` lanciano `domain_error`.
- `contextObj::slotDichiarato(pos,nome)` controlla limiti, nome nello slot e slot non
  `theUninit`: e' gia' la verifica di `LOAD_LOCAL`/`STORE_LOCAL`.

## Goals / Non-Goals

**Goals:**
- Accesso qualificato senza hash map quando la riga vede di nuovo lo stesso tipo di
  contenitore con il nome gia' dichiarato.
- Risultato sempre identico all'accesso per nome.

**Non-Goals:**
- Posizioni presunte dal compilatore, quickening, `LOAD_MODULE`.
- Mettere `LOADX`/`STOREX` in `pcodejump[]` (si valuta con le misure, vedi Open Questions).

## Decisions

### D1. Verifica per nome nello slot, non per classe o layout

La cache e' solo `mutable int cachePos=-1`. Al colpo: `c->slotDichiarato(cachePos,nome)`.
`purelexical.cpl` 13.3 proponeva di confrontare la classe vista; qui non serve: in un
contenitore i nomi sono unici per livello, quindi se lo slot `pos` contiene quel nome ed e'
dichiarato, l'accesso per nome a quel livello troverebbe proprio quello slot. Funziona con
qualunque classe, modulo o frame, e con le istanze di classi diverse che hanno lo stesso nome
nella stessa posizione. Alternativa scartata: coppia (layout, posizione) come chiave; il
layout proprio di un frame riciclato viene svuotato e riusato, quindi lo stesso puntatore puo'
indicare nomi diversi: servirebbe comunque il controllo sul nome.

### D2. Chi e' leggibile per posizione

`obj` riceve `virtual contextObj* contestoPosizionale() {return nullptr;}`; `contextObj` lo
ridefinisce restituendo `this`; `classObj` e `builtInContainer` restituiscono `nullptr`
(la classe trasforma i metodi in non legati, i builtin assegnano senza check: per loro lo
slot non e' il risultato dell'accesso per nome). Una sola chiamata virtuale, che sostituisce
quella a `load`/`store` nel caso del colpo. Alternativa scartata: `dynamic_cast` (piu' lento,
e non esclude le classi).

Il colpo e' equivalente all'accesso per nome perche' per tutti i `contextObj` rimasti il primo
passo di `load`/`store` e' lo slot dichiarato di quel livello (`contextObj::loadDirect`,
`instanceObj::loadDirect` per gli slot gia' materializzati, `methVars`/`methFuncVars` che
cercano prima nei locali) e `store` usa `storeSlot`.

### D3. Aggiornamento della cache al mancato colpo

Dopo l'accesso per nome, se il contenitore e' posizionale:
- se `nomeSlot(cachePos)` e' gia' quel nome (tipico: istanza nuova con il campo appena
  materializzato) la cache resta com'e', senza nuove ricerche;
- altrimenti `cachePos = c->posizioneDi(nome)` (una ricerca in piu', solo quando la riga ha
  visto un layout diverso); `-1` se il nome e' stato trovato risalendo (un builtin tramite un
  modulo): il prossimo accesso tornera' per nome.

Per `STOREX` l'accesso per nome e' `store`, dopo il quale anche lo slot di un'istanza e'
materializzato.

### D4. exec const e campo mutable

`cachePos` e' `mutable` in `pcodeLoadX`/`pcodeStoreX`. L'interprete e' a un solo thread e un
pcode appartiene a una sola riga di un solo programma (`purelexical.cpl` 13.4): nessuna
condivisione da proteggere.

## Risks / Trade-offs

- [Righe molto polimorfiche (ogni volta un layout diverso)] → una ricerca in piu' al mancato
  colpo (D3); nel caso peggiore costa poco piu' di oggi, nel caso tipico molto meno.
- [Un futuro contenitore il cui `load` non parte dallo slot dichiarato] → deve ridefinire
  `contestoPosizionale()` restituendo `nullptr`; annotato in AGENTS.md accanto a `classObj`.
- [Istanze nuove a ogni giro] → il campo non e' ancora materializzato, quindi il colpo manca
  comunque alla prima lettura di ogni istanza; D3 evita almeno la ricerca in piu'.

## Open Questions

- Mettere `LOADX`/`STOREX` in `pcodejump[]`: misurato durante l'implementazione con `LOADX`
  nel percorso veloce, circa il 2% sul benchmark ad accessi ripetuti, dentro il rumore di
  misura. Non aggiunto (AGENTS.md: solo i pcode davvero hot); si puo' riprovare quando il
  resto del ciclo (`LOAD`/`STORE` del modulo) sara' posizionale.

## Migration Plan

Nessuna: `.pcd` e operandi invariati.
