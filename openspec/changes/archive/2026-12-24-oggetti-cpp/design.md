## Context

Oggi `traduci.c` esegue il p-code sui tipi e scrive C++ con variabili C++. Un costrutto fuori dal sottoinsieme ferma tutta
la func. La tecnica di `fib_cc` e `test_cc` (`interpreter.cpp`) fa il contrario: riscrive ogni pcode sugli oggetti
dell'interprete, e quando non vuole tradurne uno lo fa eseguire (`prg[3].exec(intp)`). Copre tutto, ma guadagna poco.

Misure sul prototipo di `esempi/prototipo`, scritto a mano, con il C++ in un file separato che parla con l'interprete solo
con una tabella di funzioni:

| versione | visita: 5 milioni di `q.somma(k)` | creazione: 1 milione di `nodo(p, testa)` |
|---|---|---|
| interprete | 0,65 s | 0,37 s |
| ogni istruzione eseguita dall'interprete | 0,63 s | 0,36 s |
| + `int` in C++ | 0,43 s | 0,36 s |
| + attributi diretti | 0,29 s | 0,34 s |
| + chiamata diretta fra metodi | 0,08 s | 0,35 s |

Non provati nel prototipo: `try`, moduli, generici, righe degli errori, invarianti e stati.

## Goals / Non-Goals

**Goals:**
- poter segnare un metodo, una classe o un modulo senza chiedersi se si traduce;
- stesso risultato e stessi errori di cpl2 con `-c`;
- velocita' sui calcoli in mezzo a oggetti, attributi e metodi.

**Non-Goals:**
- creare oggetti piu' in fretta: il tempo e' in allocazione, GC e inizializzatori, e riguarda anche l'interprete;
- chiamate dirette fra moduli diversi: passano dall'interprete;
- tradurre il codice a livello di modulo, gli inizializzatori di attributo, le condizioni di `with` e gli invarianti;
- oggetti nelle func `native` scritte a mano;
- compilare il C++ da `--jit`.

## Decisions

### D1. Il segno sta nel sorgente
`class C(base) <I> native auto` e `module native auto` equivalgono a scrivere `native auto` su ogni func, proc e metodo con
un corpo, anche separato (`...`). Restano fuori `abstract`, le `native` scritte a mano e le leggi. Una classe derivata non
eredita il segno.

Scartata un'opzione `--all`: il `.pcd` deve sapere quali func hanno una versione C++, e ricompilando senza l'opzione (o con
`--jit`) l'informazione sparirebbe senza avviso.

### D2. Due modi di tradurre, scelti per ogni func
Prima si prova la traduzione di oggi. Se il corpo ne esce, si traduce in modo **misto**. Cosi' i corpi di oggi danno lo
stesso C++ e la stessa velocita'. Con il modo misto i contenitori restano oggetti dell'interprete: un `a[i]` costa una
chiamata, circa 4 volte meno che in cpl2 secondo le misure di `contenitori-cpp`, ma piu' che nel modo di oggi.

### D3. `passo`: un'istruzione eseguita dall'interprete
Nel modo misto ogni pcode senza traduzione diventa `passo(ctx, k)`: l'interprete mette `pc` sull'istruzione `k` del corpo e
la esegue. I pcode che saltano dicono se hanno saltato, e il C++ fa il `goto`. Le righe degli errori sono giuste perche' `pc`
lo e'.

`k` conta le istruzioni del corpo senza le `LINE`. L'impronta non comprende le righe, quindi spostare il codice non deve
cambiare i numeri. L'interprete costruisce la tabella da `k` a `pc` quando collega la libreria.

Un'eccezione non attraversa il C++ della libreria: `passo` la conserva e dice che c'e' stato un errore, come fanno gia' le
funzioni dei contenitori. All'uscita l'interprete la rilancia.

### D4. Dove stanno i valori
- `int`, `float`, `bool`, `str` temporanei: in C++. Si mettono sulla pila dell'interprete solo se li consuma un `passo`.
- Variabili locali di quei tipi: in C++, tranne quelle che un `passo` legge o scrive per nome (per esempio `@v`, o la
  variabile di un `for each`), che stanno nel frame.
- Oggetti: sempre sulla pila dell'interprete o nel frame, dove il GC li vede. Il C++ puo' tenere un puntatore solo a un
  oggetto che e' anche li'. Il GC non sposta gli oggetti, quindi il puntatore resta buono.

Scartato un `lockgc_ptr` per ogni variabile, come in `fib_cc`: costa di piu' e lega la libreria alle classi dell'interprete.

Un valore che arriva dall'interprete con un tipo dichiarato noto si controlla quando diventa C++.

### D5. Controlli di tipo
Il codice tradotto controlla come con `-c`. Durante un `passo` il controllo e' acceso, tranne che per una chiamata: la func
chiamata segue le regole con cui gira il programma.

### D6. `try` in C++
`pcodeTry` esegue il suo corpo in un ciclo dell'interprete: con `passo` tutto il `try` tornerebbe interpretato. Si traduce
con un `try` C++ e due funzioni della tabella: una ricorda l'altezza della pila, l'altra prende l'errore e prova i `catch`
con le regole di `CATCH`.

### D7. Attributi
Se la classe del valore e' nota dal tipo dichiarato, e' del modulo, e l'attributo ha tipo `int`, `float`, `bool` o `str`, la
lettura e la scrittura sono una chiamata alla tabella, con una memoria della posizione come `LOADX`. La scrittura diretta
vale solo per un attributo senza segni nel layout: costanti, guardati e classi con invarianti prendono la strada di sempre.

### D8. Chiamate dirette
Un corpo **senza frame** e' un corpo che non usa `passo`: solo valori C++, attributi e altre chiamate dirette. Di questi si
genera anche una funzione C++ che riceve `this` e gli argomenti. Una chiamata a una func o proc del modulo va li'
direttamente, perche' il nome e' costante. Una chiamata `o.m()` prima controlla che la classe dell'oggetto abbia proprio
quel corpo per `m` (la risposta si ricorda per classe); altrimenti chiama l'interprete, che trova la ridefinizione.

I contratti si eseguono come oggi fra func tradotte. I metodi dentro un `with` e quelli di classi con invarianti passano
sempre dall'interprete.

### D9. Generici
Una func, un metodo o una classe generica ha un solo corpo C++ per tutte le istanziazioni. Un valore di tipo `T` e' un
oggetto: niente velocita' in piu' sui calcoli con `T`, ma il resto del corpo si traduce.

### D10. La nota
`--native` e `--build` scrivono su stderr, per ogni func in modo misto in cui piu' di meta' delle istruzioni e' eseguita
dall'interprete, `<x>.cpl:<riga>: note: native 'f': 12 of 15 instructions run in the interpreter`. Non conta come errore.
Le `LINE`, le `LABEL` e i `POP` non si contano. Sostituisce l'errore `cannot translate`, che oggi avvisa di una func lenta.

### D11. Interfaccia, versione 4
`cpl2_call4` comincia con `cpl2_call3` e aggiunge la tabella degli oggetti, con puntatori opachi: la libreria non conosce
`obj` ne' `interp`. La versione 4 si dichiara solo se una func usa il modo misto. `test/native_v1`, `v2` e `v3` non si
toccano; si aggiunge `v4`.

Nella firma scritta in `NATIVE` un tipo diverso da quelli di oggi e' la lettera `any`; a dire se e' cambiato pensa
l'impronta, che comprende il p-code dei tipi. L'impronta di un corpo misto comprende anche i tipi degli attributi e i metodi
che usa direttamente.

### D12. `verify`
Un corpo segnato e' lo stesso corpo cpl2, quindi gli esiti devono essere gli stessi con e senza il segno. Oggi `verify` non
impara dal corpo di riserva di una `native ...`, perche' il C++ puo' essere diverso; per `native auto` quel limite si toglie.

## Risks / Trade-offs

- **Effetto sulla pila di ogni pcode.** Il traduttore deve sapere quanti valori consuma e lascia ogni istruzione eseguita da
  `passo`: un errore li' e' una pila sbagliata. -> Tabella unica, controllata a ogni `passo` in una compilazione di prova, e
  programmi casuali con classi.
- **L'inlining di `run()` e' fragile** (lezione di `traduzione-cpp`). -> Funzioni della tabella fuori linea; callgrind e
  tempo a orologio di `fib` e del ciclo di metodi prima e dopo.
- **GC e puntatori C++.** Un puntatore a un oggetto non piu' raggiungibile e' un errore che si vede di rado. -> Prove con una
  raccolta a ogni allocazione e con ASan.
- **Un modulo intero compila piu' lentamente.** -> Si misura e si scrive nella guida.
- **Una func piccola chiamata dall'interprete** puo' non guadagnare niente: si paga il confine. -> Si misura e si scrive.
- **Il guadagno e' stimato su un programma solo.** -> Le misure si rifanno sul C++ generato, anche con attributi letti da
  classi derivate e con ridefinizioni.

## Migration Plan

Si aggiunge e basta: i `.pcd` e le librerie esistenti non cambiano. Un interprete vecchio rifiuta una libreria della
versione 4 e usa il corpo cpl2. L'ordine dei compiti permette di fermarsi dopo il gruppo 3 con qualcosa di utile e corretto,
ma lento sulle classi.

## Open Questions

Nessuna che blocchi. Il limite della nota (meta' delle istruzioni) e' una prima scelta, da rivedere con programmi veri.
