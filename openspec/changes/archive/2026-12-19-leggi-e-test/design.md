# Design: leggi e test

## Context

Vedi proposal.md per il perche'. Stato di partenza:

- `func ... abstract` funziona (change funzioni-astratte): l'astratta e' un valore con la sua firma
  (`firmaType`), una chiamata da' `abstract function called`, `pure abstract` emette `PURE` prima
  di `ABSTRACT`.
- `<f>` sulle funzioni e' gia' nella grammatica (`impl`, emette `IMPLEMENTS`), ma `pcodeImplements`
  vuole una classe: su una func si ferma con `... is not a class`.
- `invariant` compila in `COMMENT "da fare invariant ..."`; resta fuori da questa change.
- I contratti hanno gia' tutto quello che serve a una legge con corpo: `post` in fondo spostati da
  `contrattiChiudi`, `old`, il flag `P` sulle chiamate (`contestoPuro`), le regole del corpo puro
  (`scope::pura`).
- I campioni sono espressioni: il loro p-code puo' essere eseguito piu' volte.

Discussione da cui vengono le decisioni: `purefunctions.cpl` sezione 13, rivista nella sessione di
esplorazione del 2026-12-19 (variabili come parametri dichiarati, qualificatore, test nel
sorgente, campioni per tipo).

## Goals / Non-Goals

**Goals:**
- leggi dichiarate e testate su funzioni e classi del modulo, con un messaggio che mostri il caso
  che fallisce;
- costo zero nell'esecuzione normale (un `GOTO` per ogni `test`, niente per le leggi);
- nessun cambio di versione del p-code.

**Non-Goals:**
- `verify` che usa le leggi come assiomi o le dimostra (change successiva, prima su int e bool);
- il tipo nominale della 13.3 (`distance d` che accetta solo le implementazioni dichiarate);
- generatori casuali (`random n`, 13.8), tolleranza `within` sui float (13.9);
- `invariant` di classi e cicli;
- uguaglianza tra istanze definita dalla classe (oggi `eq not implemented`): una legge che
  confronta istanze con `=` fallisce con quell'errore;
- leggi nei moduli importati eseguite da chi importa; leggi su metodi singoli (il soggetto e' la
  classe, le leggi chiamano i metodi).

## Decisions

### D1. `law`, non `invariant`
Un invariante e' un predicato sullo stato, controllato in certi punti dell'esecuzione; una legge e'
quantificata sui parametri, senza stato, e non si controlla da sola. Due parole tengono separati i
due significati, e `invariant` resta libero per classi e cicli. Scartato: una parola sola
distinta dalle variabili libere (13.11), perche' i parametri dichiarati (D2) tolgono le variabili
libere.

### D2. Le variabili di una legge sono parametri dichiarati
`law distance.simmetria(point x, point y) ...` invece di variabili libere prese dall'astratta.
Ogni legge dichiara cio' che usa (la triangolare ha `z`), non serve il quantificatore su un tipo
(`all point z`, non eseguibile), e la legge e' una funzione: testarla vuol dire chiamarla.
Scartato: variabili libere con legame per nome nei test (13.5).

### D3. Una legge e' una funzione nascosta con il soggetto come ultimo parametro
Il compilatore emette la legge come una func dichiarata nel modulo con un nome puntato, che il
sorgente non puo' scrivere, `law.<soggetto>.<nome>`, risultato `any`, con i parametri dichiarati e
dopo di loro un ultimo parametro nascosto chiamato come il soggetto (tipo `any`). Dentro la legge il
soggetto e' quindi un parametro e nasconde il nome del modulo: e' cosi' che "il soggetto e'
l'implementazione" (spec `function-laws`) non chiede nessun meccanismo nuovo a runtime. Ultimo e non
primo: i tipi dei parametri dichiarati si compilano prima che il soggetto sia un parametro, quindi in
`law Pila.push_top(Pila p, int v)` il tipo di `p` e' la classe `Pila` del modulo (l'astratta), e un
campione `ListaPila()` ci sta per conformita'.
- Forma a una riga: corpo `PURE`, `<espressione>`, `STORE_RESULT`, con lo scope della funzione
  marcato puro come `pure` (`scope::pura`): stesse regole e stesso `P` sulle chiamate.
- Forma con corpo: corpo normale (non puro), i `post` con il meccanismo dei contratti (cornice
  aperta come `corpoApri`, `contrattiChiudi`), `result := true` dopo il corpo; un `post` falso e' un
  errore che il test cattura. Lo scanner apre il blocco `law` solo se la riga finisce dopo la `)`
  dei parametri (`tracciaBlocchi`), cosi' `--repl` e le note "has no matching 'end'" restano giuste.
- Risultato `any` e non `bool`: con `-c` un risultato non bool sarebbe un errore di tipo del
  `result`; cosi' e' il test a dire `the condition is not a bool`.

**Niente pcode `LAW`, niente tabella delle leggi**: le leggi di un soggetto `s` dichiarato nel
modulo `m` sono i nomi `law.s.*` del contesto di `m`, nell'ordine del layout (cioe' del testo). Il
test le trova li' (il modulo del soggetto e' il contesto in cui e' dichiarato: `procObj::getCtx()`,
il `superlevel` di una classe). `Dict` salta gia' i nomi puntati. Il controllo "il soggetto e' una
func, proc o classe del modulo" e "nessuna legge ripetuta" sono del compilatore, a fine sorgente
(come `controllaPuriDifferiti`), perche' il soggetto puo' venire dopo.

Scartato: un oggetto "legge" nuovo con il suo corpo da interpretare a parte, e un pcode che
registra la legge nel soggetto (il soggetto puo' essere dichiarato dopo la legge). La funzione
nascosta riusa chiamata, frame, `P`, contratti, numeri di riga degli errori.

### D4. `<f>` sulle funzioni: un pcode dopo la funzione
Oggi `<distance>` su una func emette `LOAD distance` + `IMPLEMENTS 1` subito dopo `ENDPARM`, cioe'
**dentro il corpo**: `makeProcOrFunc` lo salta alla dichiarazione e il pcode gira a ogni chiamata,
dove `pcodeImplements` vuole una classe (da qui `... is not a class` alla prima chiamata). Per una
funzione il compilatore sposta quel p-code **dopo** `ENDFUNC`/`ENDPROC` (`emit_rotate`, come
`LOCAL` di `funzioneLocaleChiudi`) e lo chiude con un pcode nuovo, `IMPLEMENTS_FUNC <nome>`: gira una
volta, quando il modulo esegue la dichiarazione, e gli errori hanno la riga della funzione. Le
classi non cambiano (il loro `IMPLEMENTS` gira gia' nel corpo della classe). Un `.pcd` vecchio con
`IMPLEMENTS` nel corpo di una funzione continua a fermarsi alla chiamata come oggi: non e' un
cambio di formato, perche' quel p-code non ha mai funzionato.

Controlli (spec `function-conformance`): l'astratta e' un `procObj` astratto (un flag `astratto`,
messo da `makeProcOrFunc` quando trova `ABSTRACT`), `firmaType::accettaSottotipo` tra le due firme,
purezza. L'implementazione ricorda la sua astratta (`procObj::implementa`), che il test usa per
trovare le leggi.

### D5. `test` compila in un salto con i pezzi separati da TEST_SEP
```
TEST "<tipo> <Lfine>"        tipo: L leggi, E esempio con valore atteso, C esempio senza
  <f>            TEST_SEP
  <pezzo 1>      TEST_SEP    un campione, o un argomento (e alla fine il valore atteso)
  ...
LABEL Lfine
```
Il compilatore emette `TEST` alla fine e lo sposta in testa con `emit_inserisci` (conosce tipo e
numero solo alla fine). Spenta la modalita' test (o in un modulo importato, D8), `TEST` salta a
`Lfine`. Accesa, `pcodeTest` valuta ogni pezzo con un `in.ciclo()` annidato da quel punto fino al
`TEST_SEP`, che ferma il ciclo come `ENDTRY`: il valore resta in cima allo stack, dove il GC lo
vede. Gli errori si prendono come in `pcodeTry` (`erroreDaEccezione`, stack, `context` e `prg`
ripristinati). Una legge si chiama mettendo sullo stack la func nascosta, `<f>` e i valori, e
chiamando `call` (come `eseguiInizializzatori`). I due pcode sono nuovi: niente salto di versione.

Scartato: un modulo di test separato (T2 della discussione): non vede i nomi `local`.

### D6. Combinazioni e rivalutazione
Per ogni legge: per ogni parametro l'elenco degli indici dei campioni che gli appartengono, provato
con un primo giro di valutazione (`staIn` con `regolaIs`, come `is`); poi il prodotto cartesiano,
e per ogni caso i campioni del caso valutati di nuovo. Valutare due volte (una per il tipo, una per
il caso) puo' sembrare uno spreco, ma i campioni sono espressioni brevi e il costo e' solo in
modalita' test. Un campione che fallisce alla valutazione e' un fallimento del test, non della
legge.

### D7. Resoconto e uscita
I fallimenti si scrivono su stderr appena accadono (spec `law-tests`), i conteggi stanno in globali
della modalita' test e `main` stampa il riepilogo dopo l'esecuzione, anche quando il programma si e'
fermato per un errore a runtime fuori dai test, ma solo se almeno un test e' girato: `runtest` passa
`--laws` a ogni fixture e il suo rapporto, su stderr, non deve riempirsi di `test: 0 passed, 0
failed`. Il codice d'uscita e' 1 se un test e' fallito.

### D8. Solo i test del programma principale
`pcodeTest` controlla che `prg->modulo` sia il programma principale; i test dei moduli importati
sono saltati. Un modulo si testa eseguendolo da solo o con `runtest`.

## Risks / Trade-offs

- **Costruire un'istanza non e' puro** quando la classe ha inizializzatori degli attributi o un
  `Init` non puro (regola di funzioni-pure), quindi la forma a una riga di una legge non puo'
  costruire un'implementazione con stato (`Pila().Empty()` fallisce con `L is not pure`): si usa la
  forma con corpo. Rilassare la regola (costruire tocca solo l'oggetto nuovo) e' un'altra change.

- [La grammatica di `law ... ( ... ) <espressione>`: dopo `)` inizia un'espressione sulla stessa
  riga, e la forma con corpo ha invece `EOL` subito] -> due regole distinte da `EOL` dopo `)`;
  da provare con lemon prima di tutto (zero conflitti).
- [`test <f> for each [...]` somiglia al `for each`] -> `test` e' in testa all'istruzione e
  `for each` segue un nome: nessuna ambiguita' per lemon, ma va provato.
- [Combinazioni che esplodono: 10 campioni e 3 parametri sono 1000 casi] -> accettato per ora; il
  riepilogo li conta per test, non per caso.
- [Una legge che confronta istanze con `=` fallisce con `eq not implemented`] -> documentato come
  limite; scrivere la legge con metodi che restituiscono valori confrontabili.
- [Inlining sul percorso delle chiamate] -> nessun cambio a `procObj::call`; ogni modifica vicina va
  misurata con callgrind come le altre change (`fib(22)`, ciclo di metodi).

## Migration Plan

Nessuna migrazione: sintassi nuova, pcode nuovi. Un `.pcd` compilato prima gira come prima; un
programma che usava `law` o `test` come nome non compila piu' (nessuna fixture lo fa).

## Open Questions

Decise il 2026-12-19: l'opzione e' `--laws`/`-l`; l'uguaglianza tra istanze e' una change a parte.

- Leggi con un soggetto generico (`func [T] ...`): il parametro nascosto del soggetto avrebbe un tipo con
  parametri; da vedere quando servira'.
