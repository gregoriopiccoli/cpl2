# Design

## Context

Una legge `law s.n(T1 a, T2 b) <espr>` e' compilata nella func nascosta `law.s.n` del modulo, con i
parametri della legge e il soggetto come **ultimo parametro** (dentro la legge `s` e' l'implementazione
in prova); la forma a una riga e' pura (`PURE`, chiamate con `P`) e il corpo e' `<espr> STORE_RESULT
POP`. `verify` salta queste unita' (`dividiInUnita`). Una chiamata `CALL n` a una func del modulo
letta con `LOAD_LOCAL`/`LOAD_MODULE` e' **risolta** (`chiamataRisolta`): obblighi sugli argomenti,
testata del chiamato (i `pre`), effetti, un risultato **nuovo** del tipo del risultato (o nil),
coda (i `post` come ipotesi). La chiamata di un valore il cui `di` e' `@a` (un'astratta del modulo,
`astratteModulo`) da' un valore nuovo del tipo del risultato o nil, con gli effetti di una chiamata.
Ogni obbligo e' una query `q<n>.smt2` a `z3 -T:10`; `unsat` = proved. Decisioni del proprietario
(2026-12-20): le leggi sono ipotesi **segnalate** (`proved assuming laws`); primo passo sulle leggi a
una riga di func e astratte pure, con parametri `int`, `bool` o oggetti (un oggetto per identita').

## Goals / Non-Goals

**Goals:**
- Due chiamate di una func pura con gli stessi argomenti hanno lo stesso risultato (sempre, senza
  ipotesi).
- Le leggi a una riga si usano come ipotesi, e l'esito dice quando sono servite.
- Nessun obbligo oggi `proved` o `refuted` cambia esito; nessun `.ver` cambia se non ha leggi.
- Funziona con ogni risolutore SMT-LIB2 (niente quantificatori: D3).

**Non-Goals:**
- Dimostrare le leggi (obbligo `law s.n`): richiede di conoscere il risultato esatto di una
  chiamata, cosa che `verify` non fa (non apre il corpo del chiamato).
- Leggi con il corpo, leggi delle classi, di metodi, di soggetti generici.
- Risultati oggetto (`func punto P(...)`: ogni chiamata costruisce un'istanza diversa, l'identita'
  non e' una funzione degli argomenti) e risultati stringa/float/contenitore (non modellati).

## Decisions

### D1. Le applicazioni: funzioni non interpretate
Per ogni func pura `f` del modulo con risultato `int`, `int!`, `bool`, `bool!` (e per ogni astratta
pura `a` con questi risultati) si dichiarano tre simboli `f.tag`, `f.i`, `f.b`, i tre termini di un
`Val`, funzioni degli argomenti appiattiti (tre termini per argomento). Una chiamata risolta di `f`
da' come risultato `(f.tag(args), f.i(args), f.b(args))` al posto del valore nuovo; tutto il resto
della chiamata risolta (obblighi, `pre`, `post` come ipotesi, il risultato non nil del riassunto, il
tipo del risultato come vincolo) resta uguale. Il valore e' `approx`: il risultato vero non e' noto,
quindi niente `refuted` che dipenda da lui (come oggi).
- **Oggetti come identita'.** Un oggetto (tag 3) ha nel modello solo i suoi tre termini: `i` di un
  valore opaco nuovo e' una costante nuova, quindi lo stesso oggetto (letto due volte dalla stessa
  variabile) ha gli stessi termini e due oggetti diversi possono averne di diversi. Va controllato in
  implementazione che ogni valore opaco nuovo abbia un `i` proprio (non `"0"`).
- **Lo stato.** Una func pura legge gli attributi degli oggetti che riceve, che cambiano. Se un
  parametro non e' `int`/`bool`, l'applicazione prende un argomento in piu', la **versione dello
  stato**: un intero che `effetti()` (ogni scrittura di attributo o elemento, ogni chiamata non pura,
  `STOREX`, `STORESLICE`...) sostituisce con una versione nuova (un intero letterale, nessuna
  costante SMT). Anche la chiamata di una func pura e' un effetto: una func pura puo' ancora
  modificare gli oggetti che riceve (`funzioni-pure`, "Not done"), quindi `leggi(c) = leggi(c)` non
  si dimostra; con soli parametri `int`/`bool` lo stato non c'e' e l'uguaglianza vale. Con soli parametri `int`/`bool`
  non serve: una func pura legge solo parametri e costanti di modulo (congelate dal `const` profondo).
- **Astratte.** La chiamata di un valore `v` con `di` = `@a` (o di un'implementazione del modulo `g`
  con `<a>`, chiamata direttamente) e' l'applicazione di `a` con l'**implementazione come primo
  argomento** (i tre termini di `v`, o una costante per `g`): implementazioni diverse sono funzioni
  diverse, la stessa implementazione e' la stessa funzione. Per questo una legge di `a` vale per ogni
  implementazione: il soggetto e' un parametro della legge.
E' un fatto, non un'ipotesi: entra nella query di base.

### D2. Il registro delle applicazioni
L'esecuzione di un'unita' registra ogni applicazione creata (simbolo, argomenti come `Val`, versione
dello stato, condizione del cammino non serve: un'applicazione e' un termine, vale ovunque). Servono a
D3 come punti in cui istanziare le leggi.

### D3. Istanziare le leggi senza quantificatori
Una legge `law s.n(T1 x1, ..., Tk xk)` dice "per ogni x1..xk dei loro tipi, l'espressione vale
true". Invece di un `forall` (non tutti i risolutori lo trattano, e con `-T:10` e' fragile) si
istanzia a mano, come fa un risolutore con l'e-matching:
1. Dal p-code della legge si ricavano i suoi **schemi**: le chiamate del soggetto (`LOAD_LOCAL s`
   ... `CALL k P`) i cui argomenti sono parametri della legge (`LOAD_LOCAL xj`), con la posizione di
   ciascuno. `distanza(p, q) = distanza(q, p)` ha due schemi, `(p, q)` e `(q, p)`.
2. Per ogni applicazione registrata del soggetto e ogni schema, si legano i parametri della legge
   agli argomenti dell'applicazione (un parametro che compare due volte deve avere lo stesso
   argomento: si aggiunge l'uguaglianza come condizione). Un parametro non legato da nessuno schema
   rende la legge inutilizzabile (servirebbe un quantificatore).
3. Si esegue l'unita' `law.s.n` **simbolicamente** con i parametri legati, come la testata di un
   chiamato in `M_TESTA`, in un modo "ipotesi": gli obblighi impliciti della legge (overflow, operandi)
   non si registrano, e il risultato e' `ok -> risultato = true`, dove `ok` e' la congiunzione delle
   condizioni "nessun errore" incontrate. Le chiamate dentro la legge (al soggetto e ad altre func pure)
   sono applicazioni (D1), quindi `distanza(q, p)` produce l'applicazione con gli argomenti scambiati.
4. Le applicazioni nuove create al passo 3 possono a loro volta istanziare leggi: si ripete per al
   massimo **2 giri** (poi ci si ferma, come la profondita' delle chiamate annidate). Ogni istanza e'
   un'**ipotesi di legge**, tenuta a parte.
Il tipo dei parametri della legge: un parametro `int` vale per i valori `int` (tag 1, regola di `is`:
i campioni dei test sono controllati cosi'); l'istanza aggiunge alla condizione che l'argomento
appartenga al tipo (`appartiene()`), quindi un argomento che puo' essere nil non la attiva per i nil.
Solo leggi a una riga, di soggetti puri (D1), con parametri `int`/`bool`/classi del modulo/`any`.
Le altre si ignorano; `VERIFY_UNITA=1` le elenca con il motivo.

### D4. Due query e l'esito
Per ogni obbligo: la query di oggi (con le applicazioni di D1, senza ipotesi di legge). `unsat` ->
`proved`, come oggi. Altrimenti, se l'unita' ha ipotesi di legge, una seconda query che le aggiunge:
`unsat` -> `proved assuming laws`; altrimenti l'esito della prima query (`refuted` / `not proved`, con
il suo controesempio). Il riepilogo e' `verify: <p> proved, <r> refuted, <n> not proved`, con
` (<l> assuming laws)` dopo `<p> proved` quando l > 0 (i `proved assuming laws` sono contati in `p`).
Il controesempio di un obbligo non dimostrato in un'unita' con ipotesi viene dalla seconda query (uno
che rispetta le leggi). `--all` elenca le righe `proved assuming laws` come le `proved`; senza `--all` restano nascoste come
le `proved`. Il codice di uscita non cambia (1 solo se c'e' un `refuted`). Costo: la seconda query solo
per gli obblighi non dimostrati di unita' con leggi.

### D5. Perche' nessun esito di oggi cambia (quasi)
Una chiamata risolta oggi da' un valore nuovo e `approx`; con D1 da' un'applicazione, anch'essa
`approx`: un obbligo `refuted` oggi non dipendeva da quel valore (altrimenti era `not proved`), e la
query con D1 e' piu' vincolata, quindi un `proved` resta `proved`. Un `not proved` puo' diventare
`proved` (es. `assert f(x) = f(x)`): va controllato su tutti i `.ver` e documentato se succede.

## Risks / Trade-offs

- **Leggi false.** Un `proved assuming laws` su una legge falsa e' sbagliato: per questo e' segnalato
  e contato a parte. `./interpreter -l` resta il modo di controllarle.
- **Stato troppo grossolano** (D1): ogni effetto cambia la versione, anche una scrittura che non
  tocca gli oggetti passati; e' prudente (meno uguaglianze), non sbagliato.
- **Pochi giri** (D3): una catena di leggi piu' lunga non si sfrutta; si alza se serve.
- **Identita' degli oggetti** (D1): se un valore opaco nuovo avesse `i` fisso, due oggetti diversi
  sembrerebbero lo stesso: da verificare prima di tutto in implementazione.

## Open Questions

(nessuna)
