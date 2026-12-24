# Design

## Context

`sys::loadModule(name)` cerca `name` in `modules` (una mappa per nome), poi fra i nativi, poi deriva il percorso da `currentDir`, la
cartella del modulo in esecuzione. La chiave non contiene la cartella: da qui i tre difetti. `import` e' ammesso solo a livello di
modulo, fuori dai blocchi, quindi gira sempre mentre `currentDir` e' la cartella di chi lo contiene.

## Decisioni

### D1. L'identita' e' il nome completo, non il percorso

Accanto a `currentDir`, `sys` tiene un prefisso: vuoto per il programma, `geo.` mentre gira un modulo di `geo/`. Il nome completo e'
prefisso + nome scritto; il prefisso di un modulo e' il suo nome completo fino all'ultimo punto. La cache resta una mappa per nome.

Alternativa scartata: il percorso come chiave. `./x.pcd` e `x.pcd` sarebbero due chiavi, servirebbe normalizzare, e resterebbe da
scegliere quale nome mostrare quando lo stesso file e' importato con due nomi: dipenderebbe dall'ordine degli `import`.

Il prefisso si salva e si ripristina dove oggi si fa con `currentDir`, anche sulle eccezioni. Per il programma principale e'
vuoto, **non** ricavato dal nome: `a.b.pcd` ha nome `a.b`, ma i suoi import partono dalla sua cartella.

### D2. Un solo nome, dappertutto

`prg->nome` e `moduleObj::getName()` sono il nome completo, quindi lo sono gia' messaggi, classi, enum, `Save`. Mostrare il nome corto e
usare quello completo solo nella cache lascerebbe ambiguo `util:3: ...` con due `util`.

`import failed: <nome>` e gli errori di `from` restano con il nome scritto: parlano della riga dell'`import`.

### D3. Prima i nativi, poi la cache

Il nome **scritto** si cerca fra i nativi prima di aggiungere il prefisso: `import math` e' il nativo da ogni cartella. Un file
`geo/math.pcd` si raggiunge da fuori come `geo.math`. I nativi stanno in una mappa separata: oggi un programma `time.pcd`
occupa la chiave `time` e il suo `import time` da' se stesso, contro la spec `native-modules`.

### D4. Retrieve

Il nome nel file si risolve **dalla cartella del programma**, con prefisso vuoto, anche se `Retrieve` e' chiamata mentre si carica un
modulo di una sottocartella (oggi usa `currentDir`). La cartella del programma si conserva all'avvio.

File scritti prima: se il nome non si trova cosi', si cercano fra i moduli gia' caricati quelli il cui nome completo finisce con `.`
+ il nome. Uno solo: e' quello. Piu' d'uno: errore che li nomina. Nessuno: `module not found`, come oggi.

Un nome corto che per caso corrisponde a un file accanto al programma prende quello: e' il comportamento di oggi.

### D5. verify

`caricaModulo` riconosce gia' i file per percorso, ma `nomeQ` e' il nome del primo `import`, con `#2` per gli omonimi. Diventa il nome
completo, calcolato come nell'interprete: spariscono i `#`, e i messaggi di `class C` restano uguali a quelli dell'interprete. Un
modulo che importa il programma principale (import incrociato) va riconosciuto come il principale.

### D6. Compatibilita'

Il p-code non cambia: `PCODE_VERSIONE` resta, e un `.pcd` vecchio e uno nuovo dello stesso sorgente sono identici. Non si puo'
quindi distinguere un programma «di prima» e lasciargli il comportamento di prima. L'eccezione tocca solo i programmi con moduli in
sottocartelle che importano altri moduli:

| caso | prima | dopo |
|---|---|---|
| stesso file con due nomi | eseguito due volte, variabili doppie | una volta, variabili condivise |
| due file con lo stesso nome | il secondo import riceve il primo file | ognuno il suo |
| nomi stampati | come scritti nel primo import | completi |

## Rischi

- Un programma che confronta il testo di `e.Module()` o di `? istanza` puo' cambiare esito → documentato nel manuale.
- Collegamenti simbolici e maiuscole su Windows: `geo` e un collegamento `geo2` verso `geo` restano due moduli, come oggi.

## Non incluso

`module local` (change successiva), un percorso di ricerca dei moduli, `import` verso la cartella superiore.
