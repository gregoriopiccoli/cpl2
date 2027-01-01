# I thread in cpl2

Un **thread** esegue una func o una proc mentre il resto del programma va avanti. Serve quando si aspetta: due programmi lanciati, la risposta di un
altro computer, una pipe da scrivere mentre se ne legge un'altra.

Serve anche a fare prima: i thread di cpl2 girano **insieme**, uno per core. Quattro calcoli lanciati con `start` durano quasi quanto uno solo, se il
computer ha quattro core liberi. Fra due thread che non si aspettano l'ordine non è prevedibile, e può cambiare da una volta all'altra: quando conta, si
usa `Join`, `own` o un canale.

Ogni blocco `cpl2` di questo manuale è un programma intero, e il blocco `output` che lo segue è quello che stampa con
`./cpl2 -c`.

## Indice

1. L'esempio di partenza
2. `start`, `Join`, `Result`, `Finished`
3. Gli errori di un thread
4. Aspettarne tanti: `Join` e `JoinAny`
5. Gli argomenti si cedono
6. Le variabili di modulo
7. `shared` e `own`
8. `own ... when`: aspettare che una cosa sia vera
9. Che cosa resta a chi, dopo `own`
10. I canali
11. Pipe e programmi
12. La fine del programma
13. `verify`
14. Regole in breve
15. Quanto si guadagna
16. Cosa non c'è ancora

---

## 1. L'esempio di partenza

`start` davanti a una chiamata la esegue in un thread, e il programma prosegue. `Result()` aspetta che finisca e dà il risultato.

```cpl2
import time

func int doppio(int! n)
  time.Sleep(50)
  result := n * 2
end

var thread[int] a := start doppio(4), b := start doppio(5)
? "lanciati"
? a.Result() + b.Result()
```
```output
lanciati
18
```

Le due attese di 50 millisecondi si sovrappongono: il programma ne dura circa 50, non 100.

## 2. `start`, `Join`, `Result`, `Finished`

`start` vuole una chiamata, scritta come tutte le altre: argomenti per nome, default, `x!`. Si lanciano func, proc e metodi scritti in cpl2, anche
generici; non una classe o un built-in, né si passa una variabile con `@`.

| | |
|---|---|
| `thread[int]` | il tipo del valore di `start` per una func con risultato `int` |
| `thread` | quello per una proc; come tipo di una variabile accetta qualunque thread |
| `t.Join()` | aspetta che finisca |
| `t.Result()` | aspetta e dà il risultato; per una proc è un errore |
| `t.Finished()` | dice se è finito, senza aspettare |

```cpl2
class Conto
  var int! saldo := 0
  func int! versa(int! quanto, int! volte := 1)
    pre quanto > 0
    saldo := saldo + quanto * volte
    result := saldo
  end
end

proc saluta(str! chi)
  ? "ciao ", chi
end

var Conto c := Conto()
var thread[int] t := start c.versa(5, volte := 3)
? t.Result(), " ", t.Finished()

var thread s := start saluta("Ada")
s.Join()

try
  start Conto().versa(-1)
catch (error e)
  ? e.Line(), ": ", e
end
```
```output
15 true
ciao Ada
22: pre failed
```

Gli argomenti si legano e i `pre` si controllano **prima** che `start` torni: un argomento sbagliato è un errore del punto che lancia.

`start`, `own`, `when` e `shared` non sono parole riservate: `start := 1` resta una variabile. Per questo `start (` è la chiamata di una func che si
chiama `start`: il thread di un'espressione fra parentesi si lancia dopo averla messa in una variabile.

### `start max`: non più di tanti thread

`start max 8 f(x)` lancia un thread solo se quelli vivi sono meno di 8. Se sono già 8 la chiamata si esegue subito, lì dove è scritta, nel thread
che l'ha fatta. Serve quando non si sa prima quanti `start` verranno eseguiti, per esempio in una ricorsione:

```cpl2
func int! fib(int! n)
  if n < 2
    result := n
  else
    result := fib(n - 1) + fib(n - 2)
  end
end

func int! fibt(int! n)
  if n < 15
    result := fib(n)
  else
    var thread[int]! a := start max 8 fibt(n - 1)
    var int! b := fibt(n - 2)
    result := a.Result() + b
  end
end
? fibt(20)
```
```output
6765
```

- Il massimo è un numero o un nome: `start max 8 f(x)`, `start max N f(x)`, `start max conf.thread f(x)`. Per un calcolo si usa una variabile. Con 0 non si crea
  nessun thread.
- Si contano tutti i thread vivi del programma tranne il principale: anche quelli di uno `start` senza `max` e quelli che stanno aspettando.
- Dopo un lavoro minuscolo, più breve di 0,1 millisecondi, il suo posto resta chiuso per 4 millisecondi: intanto la chiamata si può fare sul posto anche se i
  thread sono meno del massimo. Passare a un altro un lavoro così costa più che farlo.
- Il valore è sempre un `thread[T]`. Se la chiamata è stata fatta sul posto è già finito: `Finished()` è `true` e `Result()` non aspetta.
- **Le regole sono le stesse nei due casi**: gli argomenti si cedono, le variabili di modulo devono essere costanti o `shared`, un errore del corpo esce da
  `Result` o `Join`. Così un programma non funziona o si ferma a seconda di quanti thread ci sono in quel momento.
- Non si può usare con un generatore (`start: max cannot be used with a generator`) né mentre si ha un `own` aperto, anche in chi ha chiamato
  (`start: max cannot be used inside own`): il corpo potrebbe volere un'altra variabile.
- `max` resta un nome dappertutto: `start max(3)` lancia una func che si chiama `max`.

**Va usato per i calcoli, non per i thread che si parlano.** Una func che aspetta qualcosa da chi l'ha lanciata, per esempio un valore da un canale, se gira
sul posto non lo riceverà mai, perché chi l'ha lanciata è fermo ad aspettare lei:

```cpl2
proc legge(channel[int]! c)
  ? c.Next()
end

var channel[int]! c := channel[int](1)
var thread t := start max 0 legge(c)
try
  t.Join()
catch (error e)
  ? e
end
```
```output
all threads are waiting
```

Due consigli per andare davvero più veloci, con i tempi nella sezione 15:

- **Una soglia**, come `n < 15` qui sopra: sotto una certa grandezza si chiama la func normale. Senza, il programma non va più piano che in fila, o di poco, ma
  guadagna meno: il primo `start max` che trova un posto è quasi sempre un lavoro minuscolo. La soglia giusta lascia lavori di almeno un millisecondo; in un corpo
  tradotto in C++ va quindi più in alto.
- **Lanciare solo il primo ramo** e fare l'altro direttamente: chi lancia, invece di aspettare, lavora.

### `start pool`: i lavori in più aspettano

`start pool 4 f(x)` mette il lavoro in coda, e chi lancia prosegue sempre. Se ne eseguono al massimo 4 per volta, nell'ordine in cui sono arrivati:

```cpl2
import time

func int! lavora(int! n)
  time.Sleep(10)
  result := n * n
end

var array[thread[int]]! tt := [start pool 4 lavora(n) for each int! n in [1, 2, 3, 4, 5, 6, 7, 8, 9, 10]]
var int! somma := 0
for each thread[int]! t in tt
  somma := somma + t.Result()
end
? somma
```
```output
385
```

- Il valore è un `thread[T]` come per gli altri `start`; finché il lavoro è in coda `Finished()` è `false`.
- **`Result()` e `Join()` su un lavoro ancora in coda lo eseguono subito**, nel thread che lo chiede: starebbe comunque fermo ad aspettarlo. `JoinAny` invece aspetta.
- **Occupa un posto** chi calcola o aspetta qualcosa da fuori (una pipe, un socket, un programma, `time.Sleep`). Chi aspetta un altro thread, un canale o un `own` lo
  lascia, e parte il prossimo. Quando si sveglia prosegue subito: per un momento possono essercene più di 4 in esecuzione. Un'attesa più breve di 20 millisecondi
  può tenere il posto.
- Contano solo i lavori del pool, non il principale né gli altri thread. (`start max` invece conta tutti i thread, compresi quelli del pool.)
- La coda è una per tutto il programma. Se i numeri sono diversi, il primo della coda parte quando quelli in esecuzione sono meno del **suo** numero, e gli altri
  aspettano lui.
- Le regole sono quelle di `start`. Gli argomenti si cedono e i `pre` si controllano alla riga dello `start`, anche se il lavoro partirà molto dopo; un errore del
  corpo esce da `Result` o `Join`.
- Il numero va scritto come per `max`, ed è almeno 1. Non si può usare con un generatore (`start: pool cannot be used with a generator`). Dentro `own` si può.
- Alla fine del programma si eseguono anche i lavori rimasti in coda. Se il principale si ferma per un errore, no.

Quale usare:

| | se i posti sono finiti | per |
|---|---|---|
| `start f(x)` | un thread in più | pochi thread, o thread che durano quanto il programma |
| `start max n f(x)` | `f(x)` la esegue chi lancia, subito | dividere un calcolo; chi lancia non ha altro da fare |
| `start pool n f(x)` | in coda | tanti lavori indipendenti; chi lancia ha altro da fare |
| un canale e qualche `start` | chi scrive aspetta | lavori che arrivano senza fine: la coda del pool non ha un limite |

## 3. Gli errori di un thread

Un errore ferma solo il suo thread. Lo riceve chi chiama `Join()` o `Result()`, ogni volta, con la riga dove è nato.

```cpl2
proc legge(int! k)
  raise(k, "dato " + Str(k) + " guasto")
end

var thread t := start legge(7)
for int i := 1 to 2
  try
    t.Join()
  catch (error e)
    ? e.Line(), ": ", e, " (", e.Value(), ")"
  end
end
```
```output
2: dato 7 guasto (7)
2: dato 7 guasto (7)
```

Un errore che nessuno ha chiesto non si perde: alla fine del programma va su stderr, e il codice di uscita è 1.

## 4. Aspettarne tanti: `Join` e `JoinAny`

`Join(tt)`, con un array di thread, li aspetta **tutti**, anche quando qualcuno è fallito, e poi rilancia l'errore del primo fallito nell'ordine
dell'array.

`JoinAny(tt)` aspetta il primo che finisce e ne dà la **posizione**. Non rilancia il suo errore. Togliendolo dall'array si ricevono i thread nell'ordine
in cui finiscono:

```cpl2
import time

func str! lavoro(str! nome, int! ms)
  time.Sleep(ms)
  result := nome
end

var array[thread[str!]] tt := [start lavoro("lento", 150), start lavoro("svelto", 10), start lavoro("medio", 70)]
while tt.Len > 0
  var thread[str!]! t := tt.Remove(JoinAny(tt))
  ? t.Result()
end

var array[thread[str!]] due := [start lavoro(n, 5) for each str! n in ["a", "b"]]
Join(due)
? [t.Result() for each thread[str!]! t in due]
```
```output
svelto
medio
lento
[a,b]
```

## 5. Gli argomenti si cedono

La regola è una sola: **quello che si può modificare e si passa a un thread diventa suo**. Vale per array, dict, tuple, istanze, file, pipe, socket, e
per tutto quello che un oggetto raggiunge. Chi lo usa ancora riceve un errore con la riga dello `start`. Numeri, stringhe, date e valori `const` non
cambiano mai, e restano a tutti.

```cpl2
func int somma(array[int]! a)
  result := 0
  for each int! x in a
    result := result + x
  end
end

var array[int] a := [1, 2, 3]
var array[int] stesso := a
var thread[int] t := start somma(a)
try
  ? stesso[0]
catch (error e)
  ? e.Line(), ": ", e
end
? t.Result()

-- la variabile si puo' riusare con un valore nuovo
a := [10]
? a.Len

-- chi vuole tenere l'array passa una copia, o lo dichiara const
var array[int] mio := [4, 5]
const array[int] FISSO := [6, 7]
? (start somma(mio.Clone())).Result(), " ", (start somma(FISSO)).Result(), " ", mio.Len, " ", FISSO.Len
```
```output
12: the value was handed over to a thread at m:10
6
1
9 13 2 2
```

Si cede l'**oggetto**, non la variabile: anche `stesso`, che è un altro nome dello stesso array, non vale più. Con un metodo si cede anche l'istanza. Il
risultato fa il giro opposto: passa a chi lo chiede per primo con `Result()`.

Chi non vuole cedere ha tre scelte:

| | |
|---|---|
| `x.Clone()` | una copia per uno |
| `const` | tutti leggono, nessuno modifica |
| `shared` | tutti modificano, uno alla volta (sezione 7) |

Non si possono cedere un oggetto che ha osservatori collegati fuori da quello che si cede, un `Timer` acceso, un generatore già iniziato, un valore già
ceduto. In questi casi `start` è un errore e non ha ceduto niente.

Un file, una pipe, un socket, uno zip e un generatore hanno un **thread proprietario**: quello che li ha creati o che li ha ricevuti. Usarli da un altro,
magari attraverso una costante, è `the file belongs to another thread`.

## 6. Le variabili di modulo

Un thread usa le sue variabili, i suoi parametri, le costanti, le func, le classi, gli enum e i tipi. Una variabile di modulo che non è `shared` è un
errore, in lettura e in scrittura, qualunque sia la strada per arrivarci.

```cpl2
var int n := 1
const int SCONTO := 3

proc stampa()
  ? SCONTO
  ? n
end

try
  (start stampa()).Join()
catch (error e)
  ? e.Line(), ": ", e
end
? n
```
```output
3
6: 'n' is not shared: a thread cannot use it
1
```

Il thread principale, quello da cui il programma comincia, usa le sue variabili come sempre. Solo lui carica moduli (`import`, `Retrieve` di un modulo
non ancora caricato), usa `term`, `ipc` e i `Timer`, ed emette gli eventi di un modulo.

## 7. `shared` e `own`

`shared`, dopo la lista di un `var` a livello di modulo, dice che la variabile è di tutti i thread. Si usa solo dentro `own`, che la dà a uno alla volta:

```cpl2
var int n := 0 shared

proc conta()
  for int i := 1 to 1000
    own n
      n := n + 1
    end
  end
end

Join([start conta() for each int i in [1, 2, 3, 4]])
own n
  ? n
end
```
```output
4000
```

- Fuori da `own` la variabile non si può nominare, nemmeno nel codice del modulo: `'n' is shared: use it inside 'own n'`, in compilazione.
- `own a, b` ne prende più di una, tutte insieme. Due thread che scrivono `own a, b` e `own b, a` non si bloccano.
- Alla fine, anche per un errore, le variabili si lasciano.
- `own` dentro `own` è un errore, anche attraverso una chiamata, e così `Join`, `JoinAny` e `Result`: chi tiene una variabile non deve aspettare chi la
  vuole.
- Una `shared` è anche `local`: gli altri moduli la usano attraverso le proc di quello che la dichiara. Non può essere `const`.
- Una func chiamata dentro `own` riceve la variabile come parametro.

Nel corpo di `own` conviene fare poco: gli altri aspettano. Una lettura e una scrittura in due `own` separati **non** sono un'operazione sola: fra l'uno e
l'altro la variabile può cambiare.

## 8. `own ... when`: aspettare che una cosa sia vera

`own coda when coda.Len > 0` esegue il corpo quando la variabile è libera **e** la condizione è vera. Finché è falsa il thread lascia la variabile e
dorme; la condizione si riprova quando un altro finisce un `own` su una delle variabili elencate. Fra la condizione vera e il corpo nessuno si può
infilare.

Con questo una coda di lavori si scrive in poche righe:

```cpl2
var array[int] coda := [] shared
var int totale := 0 shared

proc lavora()
  var bool! avanti := true
  while avanti
    var int! k := 0
    own coda when coda.Len > 0
      k := coda.Remove(0)
    end
    avanti := k > 0
    own totale
      totale := totale + k
    end
  end
end

var array[thread] tt := [start lavora() for each int i in [1, 2, 3]]
for int i := 1 to 10
  own coda
    coda.Append(i)
  end
end
own coda
  -- uno zero per ogni thread: e' finita
  for int i := 1 to 3
    coda.Append(0)
  end
end
Join(tt)
own totale
  ? totale
end
```
```output
55
```

La condizione può usare le variabili elencate, quelle locali e le costanti, e chiamare func pure: niente altro, perché chi aspetta si sveglia solo per le
variabili elencate.

Quando tutti i thread aspettano e niente da fuori può svegliarli, il programma non resta fermo per sempre:

```cpl2
var array[int] coda := [] shared

try
  own coda when coda.Len > 0
    ? "mai"
  end
catch (error e)
  ? e.Line(), ": ", e
end
```
```output
4: all threads are waiting
```

## 9. Che cosa resta a chi, dopo `own`

Alla fine di `own` la variabile si riprende tutto quello che raggiunge, con la regola degli argomenti: gli altri nomi di quegli oggetti non valgono più.
Quello che è stato **tolto** dalla variabile resta invece a chi l'ha preso.

```cpl2
var array[dict[int]] righe := [{"a": 1}, {"a": 2}] shared

var dict[int] letta, tolta, copia
own righe
  letta := righe[0]
  copia := righe[0].Clone()
  tolta := righe.Remove(1)
end
? tolta["a"], " ", copia["a"]
try
  ? letta["a"]
catch (error e)
  ? e.Line(), ": ", e
end
```
```output
2 1
11: the value was kept by a shared variable at m:4
```

Vale anche per ciò che entra: dopo `coda.Append(ordine)` e la fine di `own`, `ordine` è della coda. Se la variabile contiene molti oggetti ogni `own` li
visita tutti (circa 0,3 microsecondi l'uno); un array di numeri o di stringhe non costa niente.

## 10. I canali

Un **canale** è una coda fra thread: uno ci mette dei valori, un altro li prende. Il limite, la fine e le attese sono già dentro, e il canale si passa come
un argomento, quindi la stessa func lavora con code diverse.

```cpl2
class ordine
  var int! numero := 0
  proc Init(int! n)
    numero := n
  end
end

proc produci(channel[ordine]! c, int! quanti)
  for int i := 1 to quanti
    c.Send(ordine(i))
  end
  c.Close()
end

-- al massimo 10 ordini in attesa
var channel[ordine]! c := channel[ordine](10)
start produci(c, 1000)
var int somma := 0
for each ordine o in c
  somma := somma + o.numero
end
? somma
```
```output
500500
```

| | |
|---|---|
| `channel[T](n)` | un canale nuovo, con al massimo `n` valori in attesa (`n` almeno 1) |
| `c.Send(v)` | mette `v` in fondo; se il canale è pieno aspetta un posto |
| `for each T x in c` | prende i valori uno alla volta; finisce quando il canale è chiuso e vuoto. Non c'è la chiave |
| `c.Next()` | il primo valore; se il canale è vuoto aspetta; se è finito è un errore |
| `c.Eof()` | aspetta un valore o la fine: `true` se è finito |
| `c.Close()` | da qui `Send` è un errore; i valori già dentro si leggono ancora. Due volte non fa niente |
| `c.Len` | quanti valori sono in attesa in questo momento, senza aspettare |

`channel` non è una parola riservata: un programma può avere una sua variabile `channel`. In un'espressione un tipo con `!` vuole un nome suo, come per i generici:
`type channel[int!] numeri`, poi `numeri(10)`.

### Quello che si spedisce si cede

La regola è quella di `start` (sezione 5): dopo `Send` l'oggetto è di chi lo riceve, e chi l'ha spedito non lo può più usare, nemmeno per leggerlo. Vale
anche per file e pipe. Per tenerlo: `c.Send(v.Clone())`, o una `const`.

```cpl2
var channel[array[int]]! c := channel[array[int]](1)
var array[int] a := [1, 2]
c.Send(a)
try
  a.Append(3)
catch (error e)
  ? e
end
c.Close()
var array[int] b := [4]
try
  c.Send(b)
catch (error e)
  ? e, " ", b
end
```
```output
the value was sent to a channel at m:3
Send: the channel is closed [4]
```

Un `Send` che fallisce non ha ceduto niente. Il canale invece è di tutti: passarlo a `start` non lo toglie a nessuno.

### Più thread su un canale

Ogni valore arriva a un solo lettore. Con più scrittori chiude chi sa che hanno finito tutti, cioè chi li aspetta:

```cpl2
proc manda(channel[int]! c, int! da, int! a)
  for int i := da to a
    c.Send(i)
  end
end

proc chiudi(array[thread]! tt, channel[int]! c)
  Join(tt)
  c.Close()
end

func int somma(channel[int]! c)
  result := 0
  for each int x in c
    result := result + x
  end
end

var channel[int]! c := channel[int](5)
start chiudi([start manda(c, 1, 50), start manda(c, 51, 100)], c)
var thread[int] a := start somma(c), b := start somma(c)
? a.Result() + b.Result()
```
```output
5050
```

`Eof()` tiene da parte il valore che ha trovato per il thread che l'ha chiesto: il suo `Next()` lo trova sempre, anche se altri leggono dallo stesso
canale. Se quel thread finisce senza prenderlo, il valore torna in testa. Con `for each` il problema non c'è.

### Smettere prima

Chi legge e non vuole altro chiama `Close()`: chi scrive ha l'errore al prossimo `Send`, anche se stava aspettando un posto, e non resta fermo per sempre.

```cpl2
proc conta(channel[int]! c)
  var int i := 0
  try
    while true
      i := i + 1
      c.Send(i)
    end
  catch (error e)
    ? e
  end
end

var channel[int]! c := channel[int](1)
var thread t := start conta(c)
for each int x in c while x <= 3
  ? x
end
c.Close()
t.Join()
```
```output
1
2
3
Send: the channel is closed
```

Se invece chi scrive si ferma per un errore senza chiudere, chi legge aspetta, e quando nessun altro thread può andare avanti ha `all threads are waiting`.
Per evitarlo si mette `c.Close()` in un `finally`.

### Un canale come `Iterable`

Una func che riceve un `Iterable[T]` va bene con un file, un generatore o un canale. `channel[S]` va dove serve `channel[T]` se `S` sta in `T`, e `Send`
controlla sempre il tipo con cui il canale è nato.

`Send`, `Next`, `Eof` e `for each` su un canale non si possono usare dentro `own`, come `Join`; mentre aspettano i `Timer` non scattano.

### `start` su un generatore

Quando un thread serve solo a produrre dei valori non occorre scrivere il canale: `start g(x)`, con `g` generatore, esegue il corpo in un thread e dà un
`channel[T]` con dentro quello che `yield` dà.

```cpl2
func str parole(str! testo) generator
  var str! p := ""
  for int i := 0 to testo.Len - 1
    if testo.Substr(i, 1) = " "
      yield p
      p := ""
    else
      p := p + testo.Substr(i, 1)
    end
  end
  yield p
end

func str maiuscole(Iterable[str]! x) generator
  for each str s in x
    yield s.Upper()
  end
end

-- una catena, uno stadio per thread
for each str s in start maiuscole(start parole("uno due tre"))
  ? s
end
```
```output
UNO
DUE
TRE
```

Una func che riceve un `Iterable[T]` non cambia: funziona con `parole(t)` e con `start parole(t)`. Le differenze sono queste:

- **Il corpo parte subito** e va avanti da solo, finché ci sono 100 valori in attesa; senza `start` esegue un pezzo ogni volta che gli si chiede un valore.
  Le sue stampe e le sue letture arrivano quindi prima.
- **`yield` cede**, come `Send`: un corpo che dopo `yield a` usa ancora `a` con `start` ha un errore.
- Gli argomenti si cedono e i `pre` si controllano allo `start`, come per ogni func.

**Un errore del corpo** arriva a chi legge, dopo i valori prodotti prima, con la riga del corpo:

```cpl2
func int misure() generator
  yield 10
  yield 12
  raise(1, "sensore spento")
end

try
  for each int x in start misure()
    ? x
  end
catch (error e)
  ? e.Line(), ": ", e
end
```
```output
10
12
4: sensore spento
```

**Chi legge può smettere quando vuole**, anche senza `Close()`: il generatore si ferma al prossimo `yield`, in silenzio. Uno infinito non impedisce al
programma di finire. Se chi legge si è fermato prima di arrivare all'errore, l'errore si ignora: senza `start` il corpo non ci sarebbe mai arrivato. Se invece
dal canale non ha mai letto nessuno, si scrive alla fine del programma, come per gli altri thread.

### Un canale o `shared`

Un canale o una variabile `shared`? Il canale quando i valori passano da un thread all'altro; `shared` quando più thread aggiornano la stessa cosa. Con una
coda piena di lavoro il canale è anche molto più svelto di `own ... when`, perché sveglia un thread solo quando serve.

## 11. Pipe e programmi

Mentre aspettano una pipe, un programma, un socket o `time.Sleep`, i thread non occupano un core. Per leggere insieme le uscite di più programmi se ne usa uno
per ciascuna:

```cpl2
import os, file

proc segui(str! nome, str! secondi)
  var file.Pipe! p := file.Pipe()
  os.Exec("sleep " + secondi + "; echo uno; sleep " + secondi + "; echo due", output := p)
  for each str! riga in p
    ? nome, " ", riga
  end
end

Join([start segui("lento", "0.25"), start segui("svelto", "0.1")])
```
```output
svelto uno
svelto due
lento uno
lento due
```

Le due pipe di uno stesso programma si possono dare a due thread, uno che scrive e uno che legge, qualunque sia la quantità di dati:

```cpl2
import os, file

proc manda(file.Pipe! p, int! n)
  for int i := 1 to n
    p.Write("riga " + Str(i))
  end
  p.Close()
end

var file.Pipe! dentro := file.Pipe(), fuori := file.Pipe()
os.Exec("sort -r", input := dentro, output := fuori)
start manda(dentro, 20000)
var int quante := 0
var str! ultima := ""
for each str! riga in fuori
  quante := quante + 1
  ultima := riga
end
? quante, " ", ultima
```
```output
20000 riga 1
```

Per lanciare venti programmi quattro alla volta bastano quattro thread che prendono da un canale (sezione 10) e chiamano `os.Exec(..., wait := true)`.

`os.Error()` è del thread che la chiama: dice com'è andata la **sua** ultima operazione. La cartella corrente (`os.Cd`) invece è una per tutto il programma.

## 12. La fine del programma

- Se il principale arriva in fondo, il programma aspetta i thread ancora vivi.
- Se il principale si ferma per un errore, gli altri vengono fermati, anche mentre aspettano; i loro `catch` e `finally` non girano.
- Con `-i` i thread vanno avanti anche mentre la sessione aspetta una riga.

I `Done` degli oggetti girano nel thread principale.

## 13. `verify`

Per ogni `start` di una func che conosce, `verify` dà l'obbligo `start of f`: le variabili di modulo che `f` usa, anche attraverso le chiamate, sono
costanti o `shared`. È lo stesso errore che si avrebbe a runtime, trovato prima:

```text
m:9: start of stampa refuted
  error: 'n' is not shared: a thread cannot use it (line 6 of stampa)
```

`not proved` vuol dire che `f` chiama codice che `verify` non segue. Gli argomenti e i `pre` di `f` si controllano allo `start` come in una chiamata; i
suoi `post` non diventano fatti, perché il thread può non aver finito.

All'inizio di `own` le variabili elencate hanno un valore qualunque del loro tipo, e la condizione di `when` vale nel corpo: in `own coda when coda.Len > 0`
la prima `coda.Remove(0)` è dimostrata. Dopo `end` il loro valore è di nuovo sconosciuto, e così il contenuto degli oggetti ceduti.

`verify` non cerca gli `own` annidati attraverso le chiamate, le attese senza fine, né gli usi di un valore ceduto.

Di un canale `verify` conosce il tipo degli elementi: controlla quello che si spedisce (`type of element`) e la capienza (`capacity of channel`). Leggere e
spedire non fanno dimenticare le variabili, perché quello che gli altri thread possono cambiare sta già dentro `own`. Che un canale sia ancora aperto al
momento di `Send` o di `Next` non lo dice: dipende dagli altri thread.
`start` su un generatore dà lo stesso obbligo `start of g`, e il risultato è un canale del tipo di `yield`.

## 14. Regole in breve

- `start f(x)` lancia; `Join`, `Result`, `Finished` sul thread; `Join(tt)` li aspetta tutti, `JoinAny(tt)` dà la posizione del primo finito.
- Si cede sempre. `Clone()`, `const` o `shared` per chi vuole tenere.
- `start max 8 f(x)` crea il thread solo se quelli vivi sono meno di 8, se no esegue `f(x)` subito. Con una soglia, e non per thread che si parlano.
- `start pool 4 f(x)` mette in coda: al massimo 4 per volta, e chi lancia prosegue. `Result` su un lavoro in coda lo esegue subito.
- `start g(x)`, con `g` generatore, dà un canale con i suoi `yield`.
- Canali: `channel[T](n)`, `Send`, `for each`, `Close`. Quello che si spedisce si cede, il canale no.
- Una variabile di modulo: costante, oppure `shared` e dentro `own`.
- `start` e `own` non si usano in una func pura né in un contratto; `yield` non si usa in `own`.
- Un thread si stampa `<thread m.f>`. `Clone` lo condivide, `Save` lo rifiuta, e si può passare a un altro thread.
- Con `native auto` si traducono in C++ anche le func con `start` e `own`. Prendere e lasciare la variabile costa come prima; vanno più veloci i calcoli.
- I thread girano insieme. L'ordine di quello che fanno due thread che non si aspettano non è prevedibile; il testo di un `?` esce sempre intero.
- Le func `native` con il corpo C++ scritto a mano girano un thread alla volta per libreria; quelle tradotte (`native auto`) girano insieme.

## 15. Quanto si guadagna

Secondi misurati su un computer con 8 core; il lavoro totale è lo stesso, diviso fra i thread.

| | senza thread | 1 | 2 | 4 | 8 |
|---|---|---|---|---|---|
| calcoli | 0,54 | 0,58 | 0,31 | 0,16 | 0,10 |
| oggetti e array | 1,09 | 1,20 | 0,72 | 0,42 | 0,30 |
| stringhe e dizionari | 0,66 | 0,72 | 0,44 | 0,25 | 0,19 |
| un `own` ogni 1.000 giri | 0,15 | 0,17 | 0,10 | 0,06 | 0,05 |
| un `own` ogni 10 giri | 0,16 | 0,17 | 0,12 | 0,32 | 0,44 |

- Chi crea molti oggetti guadagna meno di chi calcola: ogni tanto tutti i thread si fermano insieme per liberare la memoria. Per fermarsi di rado ne usano
  anche di più: nelle prove 57 MB con 8 thread, 16 senza.
- Prendere la stessa variabile con `own` di continuo **rallenta**: con uno ogni 10 giri 8 thread fanno peggio di uno. Si accumula in una variabile locale
  e si usa `own` una volta alla fine, o si dà il risultato con `Result`:

```cpl2
func int! conta(int! da, int! a)
  result := 0
  for int i := da to a
    if i mod 7 = 0
      result := result + 1
    end
  end
end

var array[thread[int]] tt := [start conta(1 + k * 25000, (k + 1) * 25000) for each int! k in [0, 1, 2, 3]]
var int! somma := 0
for each thread[int] t in tt
  somma := somma + t.Result()
end
? somma
```
```output
14285
```

- Lanciare un thread costa: conviene per lavori di almeno qualche millisecondo.
- Un `const` si legge da tutti i thread insieme, senza copiarlo e senza `own`.

### Con `start max`

La `fibt` della sezione 2, con la soglia, su 8 core (millisecondi):

| | func normale | `max 0` | `max 1` | `max 2` | `max 4` | `max 8` |
|---|---|---|---|---|---|---|
| `fibt(33)`, soglia 20 | 800 | 830 | 540 | 415 | 260 | 170 |
| `fibt(42)`, soglia 28, tradotta con `native auto` | 1.000 | 1.000 | 620 | 490 | 290 | 190 |

**Quando non c'è posto** uno `start max` è un test e una chiamata: circa 60 nanosecondi in più di una chiamata normale, in un corpo tradotto uno o due. Con uno
`start max 0` per ogni chiamata `fib(25)` passa da 22 a 30 millisecondi, e `fib(38)` tradotta da 150 a 240. Vale per una func del modulo, con tutti i parametri
passati per posizione e valori che non si cedono (numeri, stringhe, date, costanti). In C++ serve anche che gli argomenti e il risultato siano `int`, `float`,
`bool` o `str`, e che il thread stia in una variabile locale usata solo per `Result()` e `Join()`. Negli altri casi funziona lo stesso, ma una chiamata sul posto
costa circa 0,3 microsecondi.

**Senza soglia**, con `max 8`, `fib(25)` impiega circa 20 millisecondi, come in fila. In un ciclo di lavori brevi, con `max 7`: 1.500 lavori da 0,3 millisecondi
passano da 440 a 210, 10.000 da 0,02 non guadagnano niente (215 contro 185).

### Con `start pool`

Su 8 core, in millisecondi, contro un canale letto da altrettanti thread:

| | in fila | 1 | 2 | 4 | 8 |
|---|---|---|---|---|---|
| 1.000 lavori da circa 0,45 ms, `start pool` | 446 | 540 | 306 | 185 | 132 |
| gli stessi, con un canale | 446 | 470 | 279 | 172 | 139 |
| 10.000 lavori da un microsecondo, `start pool` | 10 | 52 | 74 | 98 | 149 |

Nelle ricorsioni va meglio di `start max`, perché i primi a partire sono i lavori più grandi e chi chiede un lavoro in coda se lo fa: `fib(33)` con la soglia passa da 750
a 200 millisecondi con `pool 4` (260 con `max 4`). La soglia serve lo stesso: senza, `fib(25)` ne impiega 270 invece di 16.

## 16. Cosa non c'è ancora

- `start pool` su un generatore; più pool separati; le priorità; togliere un lavoro dalla coda; un limite alla coda.
- Fermare un thread; un tempo massimo per `Join` e per `own`.
- `shared` per gli attributi di una classe.
- `term`, `ipc`, i `Timer` e `import` fuori dal thread principale. Un server `ipc` può però eseguire ogni chiamata in un thread (`docs/ipc in cpl2.md` 9).
- Aspettare il primo di più canali; canali senza posti; scegliere la capienza nello `start` di un generatore.
- La prova su Windows: il codice si compila, ma non è mai stato eseguito.
