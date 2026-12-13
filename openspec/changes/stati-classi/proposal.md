# Proposal

## Why

Molte classi hanno stati: un file è chiuso o aperto, e `read()` ha senso solo da aperto in
lettura. Oggi cpl2 lo esprime solo a mano, con campi e `pre` ripetuti in ogni metodo, e nessun
tipo può dire "un `File` aperto". La grammatica prevede già `with <expr> ... end` nel corpo di una
classe, ma senza semantica: compila, lascia un `bool` sulla pila del corpo e non controlla nulla.
Le decisioni prese in `stati.cpl` (sezioni 5.5.a e 5.8, discussioni del 2026-12-12 e 2026-12-13)
bastano a dargliene una. `local`, che protegge i campi di stato, è già implementato
(nomi-locali).

## What Changes

- Un blocco `with <condizione> [<Nome>] ... end` nel corpo di una classe definisce uno **stato**:
  le istanze vi entrano o ne escono quando cambiano i campi letti dalla condizione. I blocchi si
  possono annidare; la condizione di uno stato annidato è la congiunzione, dall'esterno
  all'interno, di tutte quelle che lo contengono.
- Il **nome** è facoltativo. Uno stato con nome:
  - è un **sottotipo** della classe, scritto `Classe.Nome` (`File.Opened`): vale in `is`,
    `switch type`, nei tipi delle variabili e dei parametri (con `--typecheck`), nelle unioni.
    Non serve un token nuovo: è `dottedid`, cioè `LOAD File` + `LOADX Opened`;
  - è un membro costante della classe, ereditato dalle derivate, soggetto a
    `name already in context` come gli altri membri;
  - su un'istanza (`f.Opened`, `this.Opened`, `Opened` nudo in un metodo) è un **predicato** in
    sola lettura: dà `true` o `false` valutando la condizione. `f.Opened` e `(f is File.Opened)`
    sono la stessa domanda.

  Uno stato senza nome è solo una guardia: nessun tipo, nessun predicato.
- Ogni metodo dichiarato in un blocco `with` ha un **pre implicito**: la congiunzione delle
  condizioni dei blocchi che lo contengono, controllata all'ingresso, prima dei `pre` espliciti
  e qualunque sia la via della chiamata (`f.read()`, `read()` nudo da un altro metodo, metodo
  preso come valore, `inherited`, chiamata qualificata). È un pre, non un invariante: dentro il
  corpo la condizione può diventare falsa, ed è così che avvengono le transizioni. I metodi
  fuori dai `with` non hanno pre impliciti.
- Ogni attributo (`var`) dichiarato in un blocco `with` è **protetto in scrittura**: ogni
  assegnazione richiede che l'istanza sia nello stato, con qualunque forma di scrittura
  (nome nudo in un metodo, `this.x :=`, `o.x :=`). La lettura resta libera.
- Regole:
  - la condizione può chiamare funzioni e metodi. Siccome si rivaluta a ogni controllo dovrà
    chiamare solo funzioni pure, ma il controllo arriverà con una change successiva: un
    modificatore come `local` che limita la funzione ai suoi parametri, mai per referenza;
  - `Init` non può stare in un `with`;
  - un attributo in un `with` non può avere un inizializzatore;
  - due metodi con lo stesso nome in `with` diversi danno già `name already in context` a
    runtime: niente dispatch per stato;
  - una ridefinizione in una classe derivata può solo allargare lo stato: un metodo dentro un
    `with` non può ridefinire un metodo ereditato.
- Le classi senza `with` e i metodi fuori dai `with` producono lo stesso p-code di oggi e non
  costano nulla in più.
- `verify` non si ferma sulle classi con stati: i nuovi pcode sono opachi, quindi sempre sicuri.
  Obblighi "state of f" e chiamate verificate (`CALL <n> V`) restano per dopo.

## Capabilities

### New Capabilities
- `class-states`: gli stati definiti da `with` nelle classi: sintassi, tipo `Classe.Stato`,
  predicato sull'istanza, pre implicito dei metodi, protezione in scrittura degli attributi,
  regole ed errori.

### Modified Capabilities
- `contract-verifier`: `verify` accetta i nuovi pcode senza fermare l'unità (`unsupported`).

## Impact

- `cpl2.gram`: la regola `classcmd ::= WITH expr EOL classcmd_list END EOL` diventa una testa
  con nome facoltativo e azioni. `cpl2.c`/`cpl2.h` vanno rigenerati.
- `parser.c`:
  - pila dei `with` aperti nella classe;
  - condizione compilata come un corpo di metodo e spostata in una funzione nascosta, come fa
    `campiInitChiudi`;
  - emissione del pre implicito nella testa dei metodi e della protezione degli attributi;
  - nuovi errori di compilazione, con una riga in `testiToken[]` se servono token.
- `pcodes.h`/`pcodes.c`: tre pcode nuovi (149-151), con `MAX_PCODE` aggiornato.
- `interpreter.cpp`/`pcodeinterp.h`:
  - registro degli stati nel `classObj`;
  - un tipo di stato che implementa `tipo`;
  - il predicato sull'istanza in `instanceObj::loadDirect`;
  - il bit `FLAG_GUARDATO` in `layout::flag`, controllato dove già si controllano
    `FLAG_COSTANTE`/`FLAG_LOCALE`;
  - la regola delle ridefinizioni in `expandBaseClasses`.
- `verify.cpp`: righe in `effetto()` per i nuovi pcode, e il pre implicito incluso nella testa.
- `AGENTS.md`, `stati.cpl`; nuove fixture `test/stati_classi*.cpl`.
- Nessun cambio di versione del p-code: si aggiungono pcode, e il p-code esistente resta valido.
