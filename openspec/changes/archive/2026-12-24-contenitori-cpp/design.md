## Context

`traduci.c` esegue il p-code sui tipi e produce C++. Un tipo e' una lettera (`i`, `f`, `b`, `s`) piu' "puo' essere
nil". Al confine passano solo valori semplici, copiati.

In cpl2 un array e' un oggetto condiviso: chi lo riceve lo modifica per tutti. Dentro ha un vettore di puntatori a
oggetti, il tipo con cui e' stato marcato e il segno di costante.

Misure fatte con un prototipo (`esempi/prototipo.h`, in una copia dell'interprete), su questa macchina:

| array ricevuto da chi chiama | cpl2 | copia intera | a pagine | una chiamata per elemento |
|---|---|---|---|---|
| ordinare 200000 `int` | 456 ms | 18 ms | 19 ms | 105 ms |
| 1000 ricerche binarie su un milione | 4 ms | circa 4000 ms | 2 ms | 1 ms |
| sommare un milione di `int` | 37 ms | 4 ms | 4 ms | 6 ms |
| 100000 somme di 3 elementi | 21 ms | - | 17 ms | 14 ms |

| dizionario, un milione di `d[k] := d.Get(k, 0) + 1` | tempo |
|---|---|
| cpl2 | 255 ms |
| ricevuto, una chiamata per operazione | 42 ms |
| locale, in C++ | 25 ms |

Il prototipo e' scritto a mano: il C++ generato potra' essere un po' piu' lento.

## Goals / Non-Goals

**Goals:**
- tradurre gli algoritmi su array e dizionari di valori semplici, anche annidati;
- stesso risultato, stessi errori, stesse modifiche visibili a chi chiama;
- una func che tocca pochi elementi non deve dipendere dalla lunghezza dell'array.

**Non-Goals:**
- `array[any]`, unioni, tuple, date, enum e istanze come elementi;
- i contenitori nelle func `native` scritte a mano (prima si prova l'interfaccia con il codice generato);
- costanti del modulo che sono contenitori: si passano come parametro;
- `for each` parallelo su due collezioni (`v:w in A : B`), `const` su un contenitore locale;
- compilare il C++ da `--jit`.

## Decisions

### D1. Gli array ricevuti si copiano a pagine
La libreria riceve un riferimento. La prima volta che il corpo tocca un elemento, si copia la sua pagina di 16; le
pagine modificate si riscrivono alla fine. La copia intera e' scartata per la ricerca binaria: 4 ms a chiamata
invece di 4 microsecondi, cioe' una func che tradotta diventa mille volte piu' lenta. Una chiamata per elemento e'
piu' semplice, ma ordina 5 volte piu' piano.

Durante la chiamata non gira codice cpl2: nessuno puo' vedere che le modifiche arrivano alla fine. `Append` non carica
niente; `Insert` e `Remove` caricano tutto, perche' spostano gli elementi.

### D2. Le modifiche tornano anche con un errore
In cpl2 le scritture fatte prima di un errore restano. Il C++ riscrive le pagine modificate prima di consegnare
l'errore (`azzera` negli esempi).

### D3. I dizionari ricevuti non si copiano
Ogni operazione chiama l'interprete: una ricerca costa gia' decine di nanosecondi, la chiamata aggiunge poco. Un
dizionario locale invece sta in C++ e usa la stessa tabella dell'interprete (`ankler/unordered_dense.h`). L'ordine di
visita per il linguaggio non e' specificato, ma cosi' e' lo stesso con e senza libreria. Compilare una libreria
chiede quella cartella accanto agli altri header, dove gia' punta `-I`.

### D4. Un oggetto resta lo stesso oggetto
`f(a, a)`, `var array[int] b := a`, `result := a`, due righe uguali in una matrice: le modifiche si vedono da tutte le
parti. In C++ una variabile contenitore e' un riferimento contato a un oggetto; per ogni oggetto dell'interprete
c'e' un solo oggetto C++ per chiamata. Non ci possono essere cicli, perche' i tipi hanno profondita' finita: il
conteggio basta.

L'interprete tiene vivi fino alla fine della chiamata gli oggetti dati o creati. Le chiamate fra func tradotte passano
il riferimento C++ e non attraversano il confine: la ricorsione di `ordina` non ricopia niente.

### D5. Il `!` degli elementi e' dell'oggetto, non della variabile
Un `array[int!]` puo' stare in una variabile `array[int]` e continua a rifiutare `nil`: provato, `a[0] := nil` da'
`array[int!]: value nil is not compatible with type int!`. Un tipo C++ diverso per i due non funzionerebbe. C'e' una
sola classe per tipo base e l'oggetto ricorda il suo tipo esatto; il traduttore toglie il controllo di `nil` in lettura
quando la variabile e' dichiarata `array[int!]`. Il tipo esatto passa il confine nei due versi, come testo.

### D6. Un letterale prende il tipo dove arriva
`[1, 2]` e `[]` in cpl2 sono aperti e si marcano entrando in una variabile, un parametro, un risultato o un altro
contenitore. Il traduttore li crea con il tipo comune dei loro elementi e li converte in quel punto, promuovendo gli
`int` a `float`. Nessun altro li tiene ancora, quindi la conversione non si vede. Un `[]` che non arriva a un tipo
(`[].Len`) resta traducibile; uno con elementi di tipi diversi no.

### D7. Che cosa si traduce
- creare: letterali, `array[T](...)`, `dict[T](...)`, comprensioni su una collezione o con chiave e valore;
- usare: `a[i]`, `a[i] := v`, `m[i, j]`, `d[k]`, `for each`, `all`/`exists`, confronto con `nil`;
- metodi: `Len`, `Append`, `Insert`, `Remove`, `Has`, `Get`, `Keys`, `Clear`, `Clone`.

`Remove` e `Get` in cpl2 sono `any`: qui il tipo e' quello degli elementi, unito a quello del `fallback`. `Values` da' un
`array[any]` e non si traduce: al suo posto `for each` o `Keys`. Non si traducono nemmeno `is` su un contenitore,
`raise` di un contenitore e il confronto fra contenitori, che in cpl2 e' un errore.

`for each` su un array lo segue dal vivo e quello su un dizionario copia le chiavi all'inizio, come in cpl2.

### D8. Interfaccia versione 3
`cpl2_call3` comincia con `cpl2_call2` e aggiunge una tabella di funzioni C: leggere e scrivere un pezzo di array,
cambiarne la lunghezza, cercare, scrivere, togliere una chiave, elencare le chiavi, creare un contenitore, chiederne
tipo e stato di costante, copiarlo, controllare una scrittura (D11). Un contenitore e' un numero dentro `cpl2_value`, che non cambia.

`--native` dichiara la 3 solo se un contenitore sta nella firma di una func tradotta. Con soli contenitori locali
basta la 2, e la libreria va anche con l'interprete di oggi.

### D9. Contenitori costanti
Un array `const` ricevuto e' segnato e le scritture danno lo stesso errore, alla riga del corpo. Dichiarare `const` un
contenitore nel corpo congelerebbe anche quello di chi chiama: non si traduce.

### D10. Senza `-c`
Senza `-c` cpl2 lascia mettere una stringa in un `array[int]`. Il C++ non puo' leggerla: l'errore e' `array[int]: value x
is not compatible with type int`. Puo' nascere anche per un elemento vicino a quello letto, perche' si carica la
pagina. Con `-c` non succede mai. E' l'estensione della differenza gia' documentata per `native auto`.

### D11. Elementi di un tipo con `with`
Un `array[positivo]` entra in un parametro `array[int]`, e le scritture eseguono il predicato. La libreria vede il tipo
base e un segno: con quel segno ogni scrittura chiede all'interprete (`check`), e anche `Clone` (`clone`), perche' solo
lui conosce il tipo intero. Un errore dentro il predicato conserva la sua riga.

## Risks / Trade-offs

- [Il traduttore cambia molto: i tipi diventano strutture] -> i test di oggi (`native_auto`, 12 semi casuali,
  `native_v2`) devono passare senza modifiche prima di aggiungere i contenitori.
- [Condivisioni sbagliate fra oggetti] -> e' il rischio principale: il generatore casuale produce anche alias,
  matrici con righe ripetute, risultati uguali a un parametro, e stampa alla fine tutti i contenitori.
- [Chiamate piccole] -> con array di pochi elementi il guadagno e' poco (17 ms contro 21): lo dice la guida.
- [Le stringhe restano lente] -> `Substr(i, 1)` conta i caratteri dall'inizio: `parole` guadagna poco. Fuori da questa
  change.
- [Memoria] -> un array ricevuto e toccato tutto occupa anche la copia, 16 byte per un `int`.
- [Windows, clang] -> non provati, come per la change precedente.
