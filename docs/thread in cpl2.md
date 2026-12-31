# I thread in cpl2

Un **thread** esegue una func o una proc mentre il resto del programma va avanti. Serve quando si aspetta: due programmi lanciati, la risposta di un
altro computer, una pipe da scrivere mentre se ne legge un'altra.

I thread di cpl2 vanno **a turno**: il codice cpl2 lo esegue uno alla volta. Chi aspetta qualcosa da fuori lascia il turno agli altri, quindi le
attese si sovrappongono e i programmi lanciati usano tutti i core; due calcoli scritti in cpl2 invece durano quanto uno dopo l'altro.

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
10. Pipe e programmi
11. La fine del programma
12. `verify`
13. Regole in breve
14. Cosa non c'è ancora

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
generici; non una classe, un built-in o un generatore, né si passa una variabile con `@`.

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

## 10. Pipe e programmi

Mentre aspettano una pipe, un programma, un socket o `time.Sleep`, i thread lasciano il turno. Per leggere insieme le uscite di più programmi se ne usa uno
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

Per lanciare venti programmi quattro alla volta bastano quattro thread che prendono da una coda (sezione 8) e chiamano `os.Exec(..., wait := true)`.

`os.Error()` è del thread che la chiama: dice com'è andata la **sua** ultima operazione. La cartella corrente (`os.Cd`) invece è una per tutto il programma.

## 11. La fine del programma

- Se il principale arriva in fondo, il programma aspetta i thread ancora vivi.
- Se il principale si ferma per un errore, gli altri vengono fermati, anche mentre aspettano; i loro `catch` e `finally` non girano.
- Con `-i` i thread vanno avanti anche mentre la sessione aspetta una riga.

I `Done` degli oggetti girano nel thread principale.

## 12. `verify`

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

## 13. Regole in breve

- `start f(x)` lancia; `Join`, `Result`, `Finished` sul thread; `Join(tt)` li aspetta tutti, `JoinAny(tt)` dà la posizione del primo finito.
- Si cede sempre. `Clone()`, `const` o `shared` per chi vuole tenere.
- Una variabile di modulo: costante, oppure `shared` e dentro `own`.
- `start` e `own` non si usano in una func pura né in un contratto; `yield` non si usa in `own`.
- Un thread si stampa `<thread m.f>`. `Clone` lo condivide, `Save` lo rifiuta, e si può passare a un altro thread.
- Con `native auto` si traducono in C++ anche le func con `start` e `own`. Prendere e lasciare la variabile costa come prima; vanno più veloci i calcoli.
  Un corpo tradotto in C++ tiene il turno finché non chiama l'interprete.
- Il turno si cambia nelle attese e, ogni pochi millisecondi, fra una riga e l'altra: una riga sola che dura molto non lo lascia.

## 14. Cosa non c'è ancora

- I thread insieme, che userebbero più core per i calcoli scritti in cpl2 (`parllelism.cpl`, 14.6). Le regole sono già quelle: i programmi non
  cambieranno.
- Fermare un thread; un tempo massimo per `Join` e per `own`.
- `shared` per gli attributi di una classe.
- `term`, `ipc`, i `Timer` e `import` fuori dal thread principale.
- La prova su Windows: il codice c'è, ma non è mai stato compilato.
