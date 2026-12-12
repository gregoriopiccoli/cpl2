# Design

## Context

La grammatica emette già `PARM_VA <nome>` / `PARM_VD <nome>` (pcode 91/92) dopo il tipo, al posto di
`PARM`, e dichiara il nome nello scope della funzione: il layout del frame e le posizioni dei
`LOAD_LOCAL` sono quindi già giusti. Nell'interprete:

- `pcodeParm::exec` aggiunge il parametro al `procParm` (contesto dei soli parametri, posizione j =
  parametro j) con il tipo preso dallo stack;
- `procParm::initParms(vars, i, parmCnt)` è il percorso caldo delle chiamate posizionali: controlla
  `pnp<parmCnt` (`too many parameters calling ... `), poi lega i passati e valuta default/`nil` per
  gli altri;
- `procParm::initParmsPerNome` passa per `abbinaArgomenti` (condivisa con i built-in), che
  restituisce per ogni parametro il valore o `nullptr` e lancia `not found`/`passed twice`/
  `too many`;
- `makeProcOrFunc` costruisce la `firmaType` (nome, tipo, `haDefault`) e il layout.

Vincolo: la spec dei parametri per nome (e questa) vieta istruzioni in più sulle chiamate
posizionali senza variadici.

## Goals / Non-Goals

**Goals:**
- Variadici posizionale e nominato per proc, func, metodi (anche `Init`, attraverso
  `callPerNome`).
- Costo nullo sul percorso caldo.

**Non-Goals:**
- Variadici nei built-in (`P_*`), nei tipi funzione scritti (`(int, int ...)`), regole di
  sottotipo per i variadici.
- Spacchettamento alla chiamata (`pa(*arr)`, `pd(**d)`): nessuna sintassi.
- Controlli sui metodi speciali (`Slice` con un variadico conta come un parametro, come oggi).

## Decisions

### D1. Il tipo del parametro è il contenitore, deciso alla dichiarazione
`pcodeParmVA::exec` prende `T` dallo stack, costruisce **una volta** un `arrayType(T)` (`dictType(T)`
per `PARM_VD`) e registra il parametro nel `procParm` con quel tipo; `procParm` ricorda la posizione
in `posVA`/`posVD` (-1 se assente). Così il frame ha come tipo dichiarato `array[T]` (sotto `-c`
`a := 5` nel corpo è rifiutato), il tipo resta tracciato dal GC come ogni tipo di slot, e marcare il
contenitore alla chiamata è solo `marchio = tipoSlot(posVA)`.
*Alternativa:* registrare `T` e costruire il tipo a ogni chiamata — un'allocazione per chiamata,
scartata.

### D2. Il percorso caldo confronta con un limite memorizzato
`procParm` ha `int limite` = numero di parametri accettabili per posizione: `numParametri()` senza
`...`, `posVA` con `...`. `initParms` diventa:

```cpp
if (parmCnt>limite) { initParmsVariadici(vars,i,parmCnt); return; }  // freddo: lancia too many se posVA<0
```

e il ramo "non passato" del ciclo, prima del default, gestisce `j==posVA`/`j==posVD` (contenitore
vuoto marcato). Il ramo "passato" non cambia. `limite` è un `int` membro letto al posto di
`dimensione()` (differenza di puntatori del vettore): stesso numero di istruzioni o meno. Va
aggiornato da `pcodeParm`/`pcodeParmDefault`/`pcodeParmVA`/`pcodeParmVD` (o calcolato in
`makeProcOrFunc`, quando la lista è chiusa). Verifica con callgrind (`Ir` di `fib(22)` e di un ciclo
di chiamate di metodi) prima/dopo, come richiesto da AGENTS.md.

Nel ciclo, per una proc con `*` chiamata per posizione, lo slot `posVD` è sempre "non passato" (sta
oltre `limite`), quindi il ramo non passato basta. Con `...` e `parmCnt<=limite` lo stesso vale per
`posVA`.

### D3. Il ramo freddo `initParmsVariadici`
Lega i primi `posVA` valori ai regolari come il ciclo esistente, crea l'array marcato, lo **lega
subito allo slot** (così il GC lo vede mentre `elemento()` alloca per la promozione), poi scrive i
valori in più con `arrayObj::elemento` (adattamento sempre, check sotto `-c` con il messaggio del
contenitore); poi i parametri dopo `...` (solo `*`, vuoto) e la pulizia dello stack come oggi.

### D4. Parametri per nome: `abbinaArgomenti` con le posizioni dei variadici
`abbinaArgomenti` riceve due argomenti opzionali `posVA`/`posVD` (default -1: i built-in non
cambiano) e due vettori in uscita (extra posizionali, coppie nome/valore non dichiarate):

- un nome uguale al nome di un variadico: `parameter '<n>' is variadic calling <f>`;
- un posizionale oltre il limite: in `extra` se `posVA>=0`, altrimenti `too many` come oggi;
- un nome non trovato: in `extraNomi` se `posVD>=0`, altrimenti `not found` come oggi.

`initParmsPerNome` lega poi i regolari come oggi e costruisce i due contenitori (legati allo slot
prima di riempirli). L'ordine di dichiarazione resta per posizione, così un default vede i
parametri prima di lui.

### D5. Stampa e firma
`procParm::print` stampa per `posVA` `T nome ...` e per `posVD` `T nome*`, dove `T` è il tipo
elemento del contenitore (`stampaTipo`). `parametroFirma` guadagna un `char variadico` (0, `.`,
`*`): `makeProcOrFunc` lo imposta; `firmaType::print` stampa `T ...`/`T*` (con il nome se
`stampaNomi`); `accettaSottotipo` salta i parametri variadici di `s` (opzione 2: si confrontano solo
i regolari, le regole esistenti invariate). Un `firmaType` scritto nel sorgente non ha mai
variadici.

### D6. Ordine controllato dal compilatore
`parserState` guadagna `parVA`/`parVD` (nome del variadico già visto nella lista corrente, o
vuoto), azzerati all'apertura della lista (`procname`/`funcname`/metodo/`eventname`). Le azioni di
`pardecl`/`pardecla` (regolari) e delle due regole variadiche controllano lo stato e chiamano
`diagPos` + `mostraRiga` sulla posizione del nome (l'`ID` è l'ultimo token letto alla riduzione:
si usa la posizione registrata da `passaToken`, come per `THIS`), contando l'errore. Il p-code
continua a essere emesso (lo stack del parser resta bilanciato). Nessuna nuova regola di
grammatica: se servono solo modifiche alle azioni, `cpl2.c` va comunque rigenerato.
*Alternativa:* controllare a runtime in `makeProcOrFunc` — errore tardivo e senza posizione,
scartata. Il runtime però non si fida del p-code: `pcodeParmVA` con un `posVA` già impostato o
dopo un `posVD` lancia `domain_error` (p-code scritto a mano).

## Risks / Trade-offs

- [Il confronto con `limite` cambia il codice generato di `initParms`] → misura callgrind prima/dopo;
  se peggiora, `limite` resta `numParametri()` per le proc non variadiche calcolato senza il
  membro, oppure si sposta il controllo dei variadici in `procObj` (flag già in cache).
- [Ordine del dict non specificato] → le fixture stampano `d.Keys()` (ordinato), non `for each`.
- [`abbinaArgomenti` condivisa con i built-in] → parametri opzionali con default -1, nessun
  cambiamento di comportamento per i built-in; i loro test esistenti lo verificano.
- [Il frame tiene `const layout*` grezzo] → invariato: il contenitore è un valore nello slot, non
  trattiene il frame.
