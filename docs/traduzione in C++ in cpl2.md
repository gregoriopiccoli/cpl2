# La traduzione in C++: come funziona `native auto`

Il compilatore di cpl2 può tradurre in C++ il corpo di func, proc e metodi. Il programma fa le stesse cose, ma i calcoli
vanno molto più veloci: un milione di chiamate di un piccolo metodo passa da 740 a 26 ms.

Questo documento spiega che cosa succede dal sorgente alla libreria e durante l'esecuzione. Per l'uso di tutti i giorni
(comandi, errori, distribuzione, funzioni C++ scritte a mano) c'è [`librerie native in cpl2.md`](<librerie native in cpl2.md>).

## 1. In breve

```
module native auto

func int! somma(int! n) n >= 0 >>
  result := 0
  for int i := 1 to n
    result := result + i
  end
end

class nodo
  var int peso := 0
  var nodo next
  func int valore(int k)
    result := peso * k
  end
end

func int totale(nodo testa, int k)
  var nodo q := testa
  result := 0
  while q <> nil
    result := result + q.valore(k)
    q := q.next
  end
end
```

```sh
./cpl2-comp --build geo.cpl
```

Da `geo.cpl` nascono quattro file:

| file | che cos'è |
|---|---|
| `geo.pcd` | il p-code di sempre, completo anche dei corpi tradotti |
| `geo_native.cpp` | il C++ generato: si può leggere, non si modifica |
| `geo_native.h` | le func che un tuo file C++ può chiamare |
| `geo.so` (`geo.dll` su Windows) | la libreria, creata dal compilatore C++ del sistema |

Chi scrive `import geo` non cambia niente. L'interprete carica `geo.pcd`, trova `geo.so` accanto e usa i corpi C++. Se
la libreria manca, esegue i corpi cpl2: il risultato è lo stesso, più lentamente.

## 2. Dove si mette il segno

| dove | che cosa si traduce |
|---|---|
| in fondo alla firma: `func int! fib(int! n) native auto` | quel corpo |
| in fondo alla riga della classe: `class nodo native auto` | tutti i suoi metodi |
| prima istruzione del file: `module native auto` | tutte le func, le proc e le classi |

Restano sempre all'interprete il codice a livello di modulo, i valori iniziali degli attributi, le condizioni dei `with` e
gli invarianti.

## 3. I passi

1. **Dal sorgente al p-code.** È la compilazione normale.
2. **Dal p-code al C++.** Il traduttore non legge il sorgente ma il p-code, seguendo i tipi di variabili e risultati: così
   non deve ripetere le regole della grammatica. Le righe del sorgente compaiono come commenti nel file generato.
3. **Dal C++ alla libreria.** `--build` chiama `c++` (o quello indicato in `CXX`). Con `--native` ci si ferma al passo 2.
4. **Il collegamento.** Al caricamento l'interprete confronta le firme e le impronte (sezione 8) e collega a ogni corpo la
   sua funzione C++.

## 4. Due tipi di corpo

Il traduttore prova prima la strada più veloce. Se il corpo contiene qualcosa che non può stare solo in C++, usa la seconda.
La scelta è automatica e si fa per ogni func.

| | corpo puro | corpo misto |
|---|---|---|
| quando | solo `int`, `float`, `bool`, `str` e i loro array e dizionari | tutto il resto: oggetti, variabili del modulo, `try`, date, tuple... |
| chi lavora | solo il C++ | il C++ per calcoli e cicli, l'interprete per gli oggetti |
| nell'esempio | `somma` | `nodo.valore`, `totale` |

### Un corpo puro

Il ciclo di `somma` diventa questo (tolte le dichiarazioni):

```cpp
  // 5: for int i := 1 to n
  s0_i = v_n;
  v1_i = INT64_C(1);
  L0:;
  if (v1_i > s0_i) {
  goto L1;
  }
  // 6: result := result + i
  s2_i = cpl2::rt::add(v_result,v1_i,6);
  v_result = s2_i;
```

- Le variabili cpl2 sono variabili C++: `n` è `v_n`, `int64_t`. Un tipo che ammette `nil` è un `nv<int64_t>`, il valore più
  un segno «c'è o non c'è».
- `s0_i`, `s2_i` sono i posti della pila del p-code. Il compilatore C++ li elimina quasi tutti.
- `add` somma e controlla il trabocco; `6` è la riga da mettere nell'errore.

È veloce perché spariscono il ciclo dell'interprete, la creazione di un oggetto per ogni numero e la ricerca dei nomi.

### Un corpo misto

Gli oggetti restano dell'interprete: il C++ li indica, non li copia. Così valgono le regole di sempre per ridefinizioni,
costanti, stati, invarianti e GC. Ecco il ciclo di `totale`:

```cpp
  // 21: while q <> nil
  L4:;
  s0_b = v_q != m.o->nil;
  if (!s0_b) {
  goto L5;
  }
  // 22: result := result + q.valore(k)
  d1 = m.metodo(v_q,z1,22);
  if (d1) {
  s1_ri = cpl2_tr::checked::nodo_valore_m1(m,m.cima(0),v_k);
  m.togli(1);
  } else {
  m.metti(v_k,0);
  m.chiama(1,22,nullptr);
  m.prendi(0,1,22,"valore",nullptr,s1_ri);
  }
```

`m` è il collegamento con l'interprete. Il C++ lo usa per:

| operazione | esempio |
|---|---|
| leggere o scrivere un attributo | `m.leggi(self,z1,14,s0_ni)` legge `peso` |
| cercare e chiamare un metodo | `m.metodo(...)`, `m.chiama(...)` |
| passare un valore all'interprete, o prenderlo | `m.metti(...)`, `m.prendi(...)` |
| far eseguire un'istruzione che il C++ non sa fare | `m.passo(k)` esegue la k-esima istruzione p-code del corpo |

`m.passo` è ciò che rende traducibile ogni corpo: un costrutto senza una versione C++ non è un errore, lo fa l'interprete
in quel punto.

**La chiamata diretta.** `m.metodo` guarda la classe vera dell'oggetto. Se il metodo da eseguire è proprio
`nodo.valore` di questo modulo, `d1` è vero e il C++ chiama la funzione C++ senza passare dall'interprete. Se una classe
derivata lo ridefinisce, si fa la chiamata normale. La strada diretta c'è quando parametri e risultato sono valori semplici
e il metodo non ha bisogno dell'interprete per le sue variabili o istruzioni.

**La memoria.** Il C++ non tiene mai un oggetto solo per sé: ogni oggetto in uso sta anche sulla pila dell'interprete o fra le
variabili della chiamata, dove il GC lo vede. `v_q` è solo una scorciatoia per raggiungerlo.

**Il posto (`z1`).** Ogni punto che usa un membro ricorda dove l'ha trovato l'ultima volta, e la volta dopo non lo cerca
più per nome.

### Un generatore

Il corpo di un generatore si ferma a ogni `yield` e riparte da lì. La funzione C++ fa lo stesso: a uno `yield` mette via le sue
variabili, segna a quale `yield` è ed esce; quando le si chiede un altro elemento le riprende e salta al punto giusto. Per

```
func int conta(int! n) generator
  var int! i := 0
  while i < n
    yield i
    i := i + 1
  end
end
```

il C++ è (senza i commenti con le righe):

```cpp
  struct stato { int r=0; int64_t v_i{}; };
  if (stato* g=m.ripresa<stato>()) {
    v_i=std::move(g->v_i);
    switch (g->r) { case 1: goto Y1; }
  }
  v_i = INT64_C(0);
  L0:;
  s0_b = v_i < v_n;
  if (!s0_b) {
  goto L1;
  }
  m.metti(v_i,0);
  m.passo(11);
  g_r = 1; goto fuori;
  Y1:;
  s0_i = cpl2::rt::add(v_i,INT64_C(1),7);
  v_i = s0_i;
  goto L0;
  L1:;
  return;
fuori: {
    stato& g=m.sospendi<stato>();
    g.r=g_r; g.v_i=std::move(v_i);
  }
```

`m.passo` esegue lo `yield`: controlla il tipo dell'elemento e lo consegna. Gli oggetti non si mettono via, perché sono già nelle
variabili del generatore. Lo stato appartiene al generatore e si libera quando questo finisce, si chiude o non serve più.

## 5. Errori e contratti

La versione C++ dà gli stessi errori di cpl2 eseguito con `-c`: messaggio, modulo e riga. Con e senza libreria,
`geo.somma(-1)` è:

```
geo:3: pre: n >= 0
```

- Nella chiamata da cpl2 i contratti li controlla l'interprete, intorno alla funzione C++.
- Nelle chiamate fra funzioni C++ li controlla il C++: per questo ogni funzione ha due versioni, `body::` (il corpo) e
  `checked::` (contratti, corpo, controllo del risultato).
- Un errore nel C++ torna all'interprete come un errore normale: si prende con `try`/`catch`.

I controlli di tipo del corpo tradotto sono sempre accesi, anche senza `-c`. Le altre differenze, poche, sono nella guida, in
«Che cosa è garantito».

`own` (`docs/thread in cpl2.md`) diventa anch'esso un `try` del C++: prima si prendono le variabili, dentro ci sono la condizione di `when` e il corpo, e
un errore qualunque le lascia prima di proseguire. Una condizione falsa lascia le variabili, aspetta e torna all'inizio della condizione, come un ciclo.

### `start max`

In un corpo puro `var thread[int] a := start max 8 f(n - 1)` diventa un test sui posti occupati e, se non ce ne sono, una chiamata C++:

```cpp
  if (cpl2::rt::pieno(cpl2_ferma,INT64_C(8)) || !wv1_a.avvia(cpl2_ferma,INT64_C(8),cpl2_tr::lancio::f,{cpl2::rt::valore(s3_i)})) {
    try {wv1_a.v = cpl2_tr::checked::f(s3_i);} catch (const cpl2::rt::lancio& l) {wv1_a.errore(cpl2_ferma,l);}
  }
```

- `wv1_a` tiene il risultato, o il thread vero se è partito, o l'errore, che uscirà da `Result()`. Un errore che nessuno chiede si scrive alla fine del
  programma, come in cpl2.
- Se `f` ha dei `pre`, uno falso è un errore dello `start`, alla sua riga.
- Vale con argomenti e risultato `int`, `float`, `bool` o `str`, e il thread in una variabile locale usata solo per `Result()` e `Join()`. Il resto, e gli altri
  `start`, li esegue l'interprete, in un corpo misto.
- Dentro un `own` aperto una func che arriva a uno `start max` gira in cpl2, che dà l'errore al punto giusto.

## 6. Quanto si guadagna

| | cpl2 | C++ |
|---|---|---|
| `fib(32)`, con i contratti | 863 ms | 13 ms |
| ordinare 200000 `int` | 585 ms | 31 ms |
| un milione di chiamate di un metodo che fa un calcolo | 740 ms | 26 ms |
| visitare 5 milioni di nodi di una lista | 690 ms | 160 ms |
| aumentare un milione di volte una variabile del modulo | 110 ms | 54 ms |
| un generatore che cerca i numeri primi fino a 100000 | 255 ms | 4 ms |
| un generatore che consegna un milione di `int` senza calcoli | 105 ms | 74 ms |
| un generatore che consegna 600000 stringhe lette da un array | 135 ms | 150 ms |
| creare un milione di nodi, chiamando dall'esterno un metodo di due righe | 380 ms | 430 ms |

Più lavoro resta al C++, più si guadagna. Entrare in una funzione C++ ha un costo: un corpo di una riga chiamato da
codice non tradotto può andare più piano, come nell'ultimo caso. Lo stesso vale per un generatore che passa soltanto valori.

Per andare più veloci:

- traduci anche chi chiama, non solo la func piccola: i passaggi fra cpl2 e C++ sono il costo principale;
- dai un tipo a variabili e attributi: con `any` il C++ non sa che valore ha davanti e lo lascia all'interprete;
- in un ciclo lungo usa una variabile locale e scrivi quella del modulo alla fine;
- tieni i calcoli su numeri e array in func separate da quelle che usano oggetti: restano corpi puri.

## 7. La nota del compilatore

Se l'interprete esegue più di metà delle istruzioni di un corpo, `--native` e `--build` lo segnalano. Con questa proc alla
riga 1 di `c.cpl`:

```
proc piuUno(int@ x) native auto
  x := x + 1
end
```

la nota è:

```
c.cpl:1: note: native 'piuUno': 3 of 4 instructions run in the interpreter
```

Non è un errore: il corpo funziona, ma tradurlo serve a poco.

## 8. Quando cambia il sorgente

Nel p-code e nella libreria c'è l'**impronta** di ogni corpo, un numero calcolato dalle sue istruzioni. Per un corpo misto
comprende anche i tipi degli attributi, delle variabili e dei risultati del modulo. Se rifai solo il `.pcd`, le impronte non
coincidono più e l'interprete usa il corpo cpl2 nuovo, con una nota:

```
geo.pcd: note: native 'somma': the cpl2 body has changed: the cpl2 body is used
```

Non può quindi succedere che giri di nascosto un corpo vecchio. Per tornare al C++ si rifà `--build`. Una libreria con
`native auto` fatta con una versione precedente di cpl2 può essere rifiutata, con una nota: girano i corpi cpl2 finché non si rifà.

## 9. Che cosa serve

| per | serve |
|---|---|
| tradurre (`--native`) | `cpl2-comp` |
| creare la libreria (`--build`) | anche un compilatore C++17 e gli header di cpl2, che stanno accanto a `cpl2-comp` |
| eseguire | `cpl2`, il `.pcd` e la libreria: niente compilatori |

La libreria vale per un solo sistema e processore; il `.pcd` va ovunque. Finora la traduzione è stata provata solo su Linux
con `g++`.

`verify` legge i corpi cpl2. Il C++ viene da quelli, quindi gli esiti valgono per tutti e due.

## 10. Come è provata

`native_test.sh` confronta l'uscita dello stesso programma con e senza la libreria, che deve essere identica:

- gli esempi di `docs/native/` e le fixture `native*` di `test/`;
- le altre fixture di `test/`, con `module native auto` aggiunto in testa;
- programmi casuali, generati da `traduci_casuali.py`, `contenitori_casuali.py`, `oggetti_casuali.py` e `generatori_casuali.py`; `max_casuali.py` in `thread_test.sh`. Python serve solo qui.

## 11. Dove sta nel codice

| file | contenuto |
|---|---|
| `traduci.c` | la scelta del tipo di corpo, i corpi puri, le impronte |
| `misto.c` | i corpi misti |
| `costruisci.c` | `--build`: il comando del compilatore C++ |
| `cpl2_auto.h`, `cpl2_contenitori.h`, `cpl2_oggetti.h` | le funzioni usate dal C++ generato: aritmetica controllata, array e dizionari, oggetti (`m`) |
| `cpl2_testo.h`, `cpl2_math.h` | stringhe e matematica, le stesse dell'interprete |
| `cpl2_native.h` | l'interfaccia fra libreria e interprete |
| `libreria.cpp`, `oggetti.cpp` | il lato dell'interprete: caricare la libreria, dare accesso agli oggetti |

## 12. Cosa non c'è ancora

- La traduzione del codice a livello di modulo.
- La creazione della libreria da `--jit`.
- Prove su Windows e con `clang++`.
- Se una classe di un altro modulo ridefinisce un metodo con un risultato di tipo diverso, il corpo C++ che lo chiama si
  ferma con un errore di tipo; in cpl2 funziona.
