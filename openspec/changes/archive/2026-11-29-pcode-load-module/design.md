# Design

## Context

Vedi proposal.md per il perche'. Stato attuale:

- **Compilatore** (`parser.c`): pila di scope in `parserState`; uno scope e' "funzione"
  (corpo di func/proc/metodo) o "non funzione" (corpo di classe, parametri di un `event`).
  Pila vuota = livello del modulo: li' `scopeDichiara` non conta e `emitLoadNome`/
  `emitStoreNome` emettono `LOAD`/`STORE`. Le azioni della grammatica chiamano gia'
  `scopeDichiara` per `var`, parametri, func/proc, class e simboli di `import`, e
  `emitLoadNome`/`emitStoreNome` per `ref ::= ID`, `dottedid ::= ID`, il test del `for` e
  `aexpr ::= ID ASSIGN expr`.
- **Contesti a runtime**: il programma principale gira in un `contextObj` (superlevel: i
  builtin), un modulo importato in un `moduleObj`; in entrambi i nomi del modulo entrano in
  ordine di esecuzione: `VAR`/`VAR_STORE`, `PROC`/`FUNC` (`makeProcOrFunc`), `CLASS`, `IMPORT`
  (first-wins). Il `superlevel` del frame di una func/proc dichiarata al livello del modulo e'
  il contesto del modulo (`procObj::ctx`). Il frame di un metodo (`methVars`/`methFuncVars`)
  cerca un nome nudo prima nei locali, poi nell'istanza, poi nella home (il modulo).
- Il frame di una func/proc usa il layout condiviso della funzione (`prepara`), salvo la copia
  privata di `layoutModificabile` per un nome fuori layout.
- `contextObj::slotDichiarato(pos,nome)` e' il controllo comune a `LOAD_LOCAL` e alla cache di
  `LOADX`.

## Goals / Non-Goals

**Goals:**
- Nomi del modulo letti/assegnati per posizione al livello del modulo e dalle func/proc.
- Risultato sempre identico a `LOAD`/`STORE`.

**Non-Goals:**
- Metodi (l'istanza puo' nascondere un nome del modulo; i campi ereditati da altri moduli non
  sono noti al compilatore).
- Hoisting dei nomi del modulo, ricorsione mutua per posizione.
- Accessi a moduli importati (restano `LOADX` con la sua cache).

## Decisions

### D1. Lo scope del modulo in fondo alla pila

`parse()` apre all'inizio uno scope di tipo "modulo" (terzo tipo, oltre a funzione e classe).
`scopeDichiara` conta nei tipi funzione e modulo; `scopePosizione` (usata per `*_LOCAL`)
cerca nello scope in cima se e' di tipo funzione **o modulo**: al livello del modulo il
contesto corrente a runtime e' il modulo, quindi `LOAD_LOCAL`/`STORE_LOCAL` sono gia' i pcode
giusti, con lo stesso controllo e lo stesso ripiego. Nessun pcode nuovo per il livello del
modulo. `scopeLibera` a fine sorgente chiude anche lo scope del modulo.

### D2. Quando emettere LOAD_MODULE/STORE_MODULE

`emitAccessoNome` prova nell'ordine:
1. locale del corpo corrente (`scopePosizione`) -> `*_LOCAL`;
2. se la pila e' esattamente [modulo, funzione] (una func/proc del modulo, non un metodo, il
   cui scope sta sopra a quello della classe) e il nome e' nello scope del modulo ->
   `LOAD_MODULE`/`STORE_MODULE <nome> <pos modulo>`;
3. altrimenti `LOAD`/`STORE`.

I nomi dichiarati nel modulo dopo la funzione non sono ancora nello scope: restano per nome.

### D3. Le condizioni a runtime, e perche' bastano

`LOAD <nome>` nel frame `c` di una func/proc fa: slot dichiarato del frame, altrimenti
`c->superlevel->load(nome)`, che nel modulo e' lo slot dichiarato del modulo, altrimenti i
builtin. `LOAD_MODULE` usa lo slot del modulo solo se tutte queste valgono:

1. `c` non e' il frame di un metodo: flag `frameDiMetodo` in `contextObj`, messo a `true` dai
   costruttori e da `recycle` di `methVars`/`methFuncVars`;
2. `c` usa un layout condiviso (`forma != &proprio`) che **non contiene il nome**: allora il
   frame non puo' avere il nome dichiarato. La verifica (una ricerca nel layout) si fa una
   volta per layout: il pcode ricorda in `mutable const layout* layoutSenzaNome` l'ultimo
   layout verificato; i layout condivisi vivono quanto la loro funzione e non cambiano, quindi
   il puntatore basta. Un layout proprio non viene mai ricordato (un frame riciclato riusa lo
   stesso `proprio` con nomi diversi);
3. `m = c->superlevel` e' un contenitore posizionale (`m->contestoPosizionale()==m`, esclude
   classi e builtin) e `m->slotDichiarato(pos,nome)`.

Allora la ricerca per nome manca nel frame e trova proprio quello slot del modulo: il
risultato coincide. Se una condizione cade, `c->load(nome)` / `c->store(nome,v)`.
`STORE_MODULE` usa `m->storeSlot(pos,v)` (promozione e check come `STORE`).

Alternativa scartata: decidere a fine funzione (backpatching) se il nome diventa locale piu'
avanti nel corpo, ed emettere `LOAD_MODULE` solo se non succede. Toglierebbe la verifica 2,
ma richiede di riscrivere p-code gia' emesso, e la verifica costa un confronto di puntatori
dopo la prima chiamata.

### D4. Pcode e percorso veloce

`P_LOAD_MODULE` 120 e `P_STORE_MODULE` 121, operando `<nome> <pos>`, classi che estendono
`localpcode` (nome internato + `pos`) con la cache del layout verificato (`idVerificato`:
l'identita' numerica del layout, mai riusata, invece del puntatore). Il percorso veloce in
`pcodejump[]` si aggiunge solo se la misura lo giustifica (come per `LOADX`): misurato
durante l'implementazione, nessun guadagno su `fib(32)`, quindi non aggiunto.

## Risks / Trade-offs

- [Il p-code generato cambia anche al livello del modulo] → i `.pcd` vecchi continuano a
  funzionare; le fixture con il p-code atteso nei commenti vanno aggiornate.
- [Un nome del modulo dichiarato in un ramo non eseguito] → le posizioni successive non
  corrispondono: ripiego per nome, piu' lento ma giusto.
- [Un futuro frame con una catena di ricerca diversa (closure, `with`)] → deve impostare
  `frameDiMetodo` o un flag equivalente; annotato in AGENTS.md.

## Migration Plan

Ricompilare per avere i nuovi pcode; `.pcd` vecchi invariati.
