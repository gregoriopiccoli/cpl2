# Design

## Context

Motivazione: vedi proposal.md. Lo stato attuale rilevante:

- **Grammatica.** `funcname ::= FUNC generic type ID` e `procname ::= PROC generic ID` valgono sia al
  modulo sia in una classe (metodi). `generic ::= LSQ generic_list RSQ` emette `COMMENT "da fare
  generics ..."` **prima** del tipo del risultato; i vincoli `T<a, b>` hanno già emesso il loro p-code
  (`parTipoAggiungi` conta i vincoli per parametro, come per le classi). Il nome della funzione non è
  ancora noto quando si riduce `generic`.
- **P-code di una func:**

  ```
  # da fare generics ...      <- oggi; diventa GENERIC_FUNC "T:0"
  LOAD T                      <- tipo del risultato
  FUNC max
  LOAD T / ARRAY_TYPE / PARM a / ENDPARM     <- firma
  ...corpo...
  ENDFUNC
  ```

- **Dichiarazione a runtime.** `FUNC` prende il tipo del risultato dalla pila; il costruttore di
  `procObj` esegue la lista dei parametri in una `run()` annidata (un punto di chiamata che esiste
  già) fino a `ENDPARM`; `makeProcOrFunc` costruisce la firma, **aggiunge il nome al contesto
  corrente** (`context->add`), lo marca costante, costruisce il layout del frame scorrendo il corpo e
  lascia `pc` su `ENDFUNC`, che non viene eseguito. `procObj::ctx` è il contesto corrente.
- **Chiamata.** `procObj::call` prende un frame e fa `recycle(ctx)`: il `superlevel` del frame è il
  contesto di dichiarazione. Un nome che il frame non ha si cerca lì.
- **Nomi del modulo nel corpo.** Il compilatore emette `LOAD_MODULE <nome> <pos>` per un nome che il
  modulo ha già dichiarato (anche il nome della funzione stessa, dichiarato da `funcname` prima del
  corpo). `contextObj::moduloPerPosizione` usa lo slot del modulo solo se il `superlevel` del frame ha
  quel nome alla posizione `pos`; altrimenti si cerca per nome.
- **Classi generiche** (change classi-generiche): `templateObj` con nome, parametri, vincoli, modulo,
  `prg`/`inizio` e una cache `{argomenti, classe}`; `istanzia` controlla numero, tipi e vincoli e
  confronta gli argomenti con `sottotipo` nei due sensi; `call`/`slice`/`GENERIC_INST` sono già lì.
  Il corpo gira in un `interp` nuovo con `eseguiProgramma`.
- **Stampa.** `procObj::getName()` è `ctx->getName() + "." + nome`; gli errori di chiamata usano
  `procParm::nomeProc`.

## Goals / Non-Goals

**Goals:**
- func e proc generiche del modulo con argomenti di tipo espliciti, sul modello delle classi;
- `T` e la ricorsione risolti dal normale percorso dei nomi, senza pcode nuovi per leggerli;
- nessun costo sulle chiamate e sulle letture di nomi delle func normali;
- il p-code dei sorgenti senza func o proc generiche identico byte per byte.

**Non-Goals:**
- l'inferenza degli argomenti di tipo (`max(a)` senza `[int]`);
- i metodi generici (`func [U] m()` in una classe, anche generica): restano `COMMENT`;
- la varianza, i vincoli che nominano i parametri, i parametri di tipo nei tipi scritti delle firme
  (`(T: T)` come tipo di un parametro funziona perché è un tipo valutato, ma niente di più);
- una cache in linea dell'istanziazione nel pcode (vedi Rischi).

## Decisions

### D1. `GENERIC_FUNC` al posto del `COMMENT`, solo al modulo
L'azione di `generic` guarda lo scope in cima: al **modulo** emette `GENERIC_FUNC "T:0 U:1"` (148,
stesso operando di `GENERIC_CLASS` senza il nome), in una **classe** il `COMMENT` di oggi. Il nome non
c'è ancora: lo legge il runtime.

A runtime `GENERIC_FUNC`:
1. toglie dalla pila i vincoli (`k` per parametro, come `GENERIC_CLASS`);
2. cerca in avanti il primo `FUNC`/`PROC` (il tipo del risultato non contiene mai quei pcode: i tipi
   firma usano `FUNC_TYPE`/`PROC_TYPE`) e ne legge il nome, poi il suo `ENDFUNC`/`ENDPROC` (i corpi
   non contengono altre funzioni);
3. dichiara il nome nel contesto corrente come **template** (costante, senza tipo dichiarato);
4. salta a `ENDFUNC`/`ENDPROC`: né il tipo del risultato né la firma sono valutati.

*Alternativa scartata:* emettere il nome nell'operando riscrivendo il p-code in `funcname` con
`emit_tronca`. Funziona, ma la scansione a runtime avviene una volta per dichiarazione e il p-code
resta quello di oggi con un pcode diverso.

### D2. Un solo `templateObj` per classi e funzioni
`templateObj` riceve un **genere** (`class`, `func`, `proc`) e la cache diventa `{argomenti, obj*
risultato, contextObj* contesto}`. Numero di argomenti, tipi e vincoli, confronto in cache, messaggi
(`<genere> m.max ...`), `call`/`callPerNome` (`is generic: give its type arguments`), `slice` e
`GENERIC_INST` restano un solo codice; solo il passo che produce il risultato si divide:
classi -> `eseguiCorpoClasse` (com'è), funzioni -> `eseguiFirma` (D3). La stampa del template è
`<generic func m.max[T]>`. `erroreSeTemplate` (template usato come tipo o base) vale per tutti e due.

`GENERIC_INST` su un valore che non è un template: una classe dà `class m.C is not generic` (com'è),
una func/proc `func m.f is not generic` / `proc m.p is not generic`, il resto `<v> is not generic`.

### D3. L'istanziazione riesegue la dichiarazione in un contesto dei parametri
`eseguiFirma(argomenti)`:
1. crea un **contesto dei parametri di tipo** (`contestoTipi`, sottoclasse di `contextObj`) con
   `superlevel` il modulo dichiarante, e vi dichiara ogni parametro come costante con il valore
   dell'argomento;
2. esegue da `inizio` (il pcode dopo `GENERIC_FUNC`) con `eseguiProgramma` in un `interp` nuovo, con
   il contesto dei parametri come contesto: il tipo del risultato si valuta con `T` legato, `FUNC`
   crea la func (la firma vede `T` risalendo al contesto) e `makeProcOrFunc` aggiunge il nome **al
   contesto dei parametri**; un flag dell'interprete (`dichiarando`, come `istanziando` per le classi)
   fa fermare la `run()` subito dopo `FUNC`/`PROC`;
3. prende la func dal contesto dei parametri e le dà il nome stampato `max[int]` (`procObj::name` e
   `procParm::nomeProc` diventano l'interno di `"max[int]"`; la chiave nel contesto resta `max`);
4. solo se tutto è andato bene, mette `{argomenti, func, contesto}` in cache.

Il contesto dei parametri vive quanto il template (tracciato dalla cache); `procObj::ctx` lo punta,
come un metodo punta la sua classe. `contestoTipi::getName()` restituisce il nome del modulo, così
`<func int m.max[int](...)>` e gli errori restano qualificati con il modulo.

Ne vengono, senza altro codice:
- **`T` nel corpo:** il frame ha come `superlevel` il contesto dei parametri, quindi `LOAD T` per nome
  lo trova lì;
- **ricorsione:** il nome `max` nel corpo, per nome, trova nel contesto dei parametri l'istanziazione
  stessa, prima del template nel modulo;
- **contratti, default, variadici, `@`, eccezioni:** è una func normale.

La cache non serve contro la ricorsione (a differenza delle classi, dove `var nodo[T] next` nel corpo
reistanzia): per questo si riempie dopo, e una firma che fallisce non lascia niente.

### D4. Il compilatore: `T` per nome, non assegnabile, non ridichiarabile
`funcname`/`procname` copiano i parametri di tipo (`parTipo`) nello scope della funzione appena
aperto (`scope::partipo`, il campo delle classi). In `emitAccessoNome`, un nome che è un parametro di
tipo della funzione corrente e non è locale si emette come `LOAD` per nome: mai `LOAD_LOCAL` (il
frame non ha quello slot: le posizioni divergerebbero) e mai `LOAD_MODULE` (anche se il modulo ha un
nome uguale). `controllaAssegnabile` rifiuta `T := ...` con il messaggio delle costanti; un `var`, un
parametro o una variabile di ciclo con il nome di un parametro di tipo è l'errore di compilazione
`'T' is a type parameter and cannot be declared`. Nei metodi (classe) niente cambia.

### D5. `LOAD_MODULE` attraverso il contesto dei parametri
Nel corpo di un'istanziazione il `superlevel` del frame è il contesto dei parametri, non il modulo:
`moduloPerPosizione` fallirebbe sempre e ogni nome del modulo si leggerebbe per nome. Il contesto
dei parametri è marcato **trasparente**: nel ramo in cui il controllo sullo slot fallisce (non su
quello che riesce), se il `superlevel` è trasparente e non dichiara il nome, si riprova con il suo
`superlevel`. Così le func normali non pagano niente sul percorso che riesce, e il nome della
funzione (dichiarato nel contesto dei parametri) continua a passare per nome (ricorsione corretta).
Si misura con callgrind (`fib(22)` e un ciclo di metodi; un ciclo che chiama una func generica che
legge un nome del modulo).

### D6. `verify`
`GENERIC_FUNC` nell'unità del modulo salta fino a `ENDFUNC`/`ENDPROC` dopo aver tolto i vincoli
(niente valore `func` per il nome: le chiamate al template e alle istanziazioni restano non risolte,
cioè opache). L'unità della funzione è quella di oggi: il tipo del risultato (`LOAD T`) e i tipi dei
parametri sono sconosciuti, quindi le obbligazioni che ne dipendono restano `not proved`. Oggi
l'unità si ferma su `COMMENT`.

## Risks / Trade-offs

- **Istanziazione ripetuta in un ciclo.** `max[int](a)` in un ciclo fa a ogni giro la ricerca in
  cache (confronti con `sottotipo`). Si mitiga assegnando l'istanziazione a una variabile; una cache
  in linea nel pcode (`GENERIC_INST` ricorda l'ultima coppia template/argomenti) si aggiunge solo se una
  misura lo giustifica.
- **Inlining fragile.** `eseguiProgramma` è il punto di chiamata già esistente di `run()`; il nuovo
  flag `dichiarando` va in fondo ai campi di `interp` (come `istanziando`). Un controllo in più in
  `pcodeFunc`/`pcodeProc::exec` è alla dichiarazione, non alla chiamata. Callgrind prima e dopo.
- **Due nomi.** La func si stampa `max[int]` ma il contesto la conosce come `max`: chi leggesse il
  nome per cercarla (`Dict` del contesto dei parametri) vedrebbe `max`. Il contesto dei parametri non
  è raggiungibile dal sorgente.
- **Nomi dei parametri di tipo uguali a nomi del modulo.** Nel corpo `T` è sempre il parametro (D4);
  per leggere il nome del modulo si scrive `thismodule.T`.

## Migration Plan

Nessuna: un `.pcd` vecchio con il `COMMENT` continua a fermarsi come prima; ricompilando gira.

## Open Questions

Nessuna: perimetro e argomenti espliciti sono decisi (esplorazione).
