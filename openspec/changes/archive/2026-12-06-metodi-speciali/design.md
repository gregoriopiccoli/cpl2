## Context

Vedi proposal.md - Why. Stato attuale in `interpreter.cpp`:

- `classObj::call(parmCnt, i)` mette una nuova `instanceObj` in `stack[sp]` e non toglie gli
  argomenti: con `parmCnt>0` lo stack resta sbilanciato. `callPerNome` non e' ridefinita:
  `obj::callPerNome` lancia `named parameters are allowed only calling proc, func or methods`.
- Le chiamate sono gia' annidate: `procObj::chiama` esegue il corpo con `interpreter.run()` e
  lascia il risultato al posto dell'oggetto chiamato; `guardiaChiamata` ripristina lo stato anche
  sulle eccezioni. Da C++ si chiama un metodo pcode mettendo sullo stack il metodo legato e gli
  argomenti e chiamando `call(n, i)`.
- `pcodeSlice`/`pcodeStoreSlice` chiamano `obj::slice(idx)`/`obj::storeslice(idx, v)`, che non
  ricevono l'interprete; il default lancia `slice not implemented`.
- `instanceObj::loadDirect` lega un metodo all'istanza (`methObj`/`methFuncObj`) e lo
  **materializza**: da li' compare nella stampa dell'istanza.
- `pcodeEndClass` esegue `expandBaseClasses()`, `checkNomiBloccati()`, `checkImplementClasses()`;
  gli errori di classe sono `domain_error` con testo `class <C>: ...`.
- `interpCorrente` (file scope) e' l'interprete in esecuzione, impostato da `interp::run()`; lo
  usano gia' i predicati `with`.

## Goals / Non-Goals

**Goals:**
- Nessun cambio di compilatore, grammatica, pcode o formato `.pcd`.
- Nessun costo per le chiamate posizionali di proc/func/metodi e per l'indicizzazione di
  array/dict/tuple.

**Non-Goals:**
- `Multislice` (piu' indici), parametri delle classi, `inherited`, operatori.

## Decisions

**D1. Posizioni dei metodi speciali calcolate a `ENDCLASS`.** `classObj` tiene `posInit`,
`posSlice`, `posStoreslice` (-1 se assenti), calcolate subito dopo `expandBaseClasses()`, quindi
compresi i membri ereditati; lo stesso passaggio fa il controllo di forma (D2). Costruire o
indicizzare non cerca piu' il nome. Alternativa scartata: cercare il nome a ogni chiamata
(`posizioneNelLayout`): una ricerca hash per ogni costruzione e ogni `[]`, senza vantaggi.

**D2. Il controllo di forma.** Lo slot deve essere un metodo (`procType()`): 1 = proc per `Init`
e `Storeslice`, 2 = func per `Slice`; il numero di parametri si legge dalla firma del metodo
(`procParm`/`firmaType`): esattamente 1 per `Slice`, 2 per `Storeslice`, qualunque per `Init`.
Un attributo con quel nome fallisce con lo stesso messaggio. Un metodo ereditato e' gia' stato
controllato nella base, ma il controllo si ripete senza costo apprezzabile (una volta per classe).

**D3. Il metodo si lega senza materializzarlo.** Per chiamare `Init`/`Slice`/`Storeslice` si
crea il `methObj`/`methFuncObj` dallo slot della classe alla posizione di D1, legato all'istanza,
senza passare da `loadDirect`: lo slot dell'istanza resta `theUninit` e la stampa non cambia
(spec: "stampa dell'istanza"). Una chiamata esplicita `c.Init(2)` passa da `LOADX` e materializza
come ogni altro metodo. Il `methObj` temporaneo vive sullo stack per la durata della chiamata, che
e' una radice del GC.

**D4. Costruttore.** `classObj::call(n, i)`: se `posInit<0` e `n>0` errore (D6) prima di creare
l'istanza; altrimenti crea l'istanza; se c'e' `Init`, mette il metodo legato al posto della classe
(`stack[sp-n]`), chiama `call(n, i)` (toglie gli argomenti e lascia il risultato), poi sostituisce
il risultato con l'istanza. Durante la chiamata l'istanza e' raggiungibile dal metodo legato sullo
stack. Senza `Init` e senza argomenti: come oggi. Lo stesso schema per `callPerNome` (nuovo
override in `classObj`), che delega a `callPerNome` del metodo legato, cosi' le regole e i
messaggi dei parametri per nome sono quelli dei metodi (`calling Init`).

**D5. Indicizzazione via `interpCorrente`.** `instanceObj` ridefinisce `slice`/`storeslice`:
spinge il metodo legato e gli argomenti sullo stack di `*interpCorrente`, chiama `call(1|2, i)`,
prende e toglie il risultato. Alternativa scartata: aggiungere `interp&` alla firma di
`slice`/`storeslice` in tutte le classi (array, dict, tupla, stringa, ...): una modifica larga per
un solo chiamante nuovo. `interpCorrente` e' sempre impostato quando un pcode esegue.

**D6. Messaggi in italiano, come gli altri errori di classe e del runtime**: `class <C>: Init deve
essere una proc`, `class <C>: Slice deve essere una func con un parametro`, `class <C>: Storeslice
deve essere una proc con due parametri`, `class <C>: senza Init il costruttore non accetta
parametri`, `class <C>: Slice non definito`, `class <C>: Storeslice non definito`. `<C>` e' il nome
della classe come in `class <C>: ...` di `expandBaseClasses`.

## Risks / Trade-offs

- [Un `Init` che lancia un'eccezione] → la guardia della chiamata ripristina lo stato;
  l'istanza resta solo sullo stack e la raccoglie il GC; l'errore e' riportato con la riga del
  corpo di `Init` come ogni errore in un metodo.
- [Il `methObj` temporaneo di ogni `[]` e' un'allocazione] → come i metodi built-in (`metodoLegato`);
  se si vedesse in un profilo, si potra' chiamare il `procObj` con un frame di metodo diretto.
- [Classi gia' scritte con un metodo di nome `Init`/`Slice`/`Storeslice` di altra forma] → falliscono
  ora alla chiusura; nei fixture di `test/` non ce ne sono (da verificare con `grep`).
