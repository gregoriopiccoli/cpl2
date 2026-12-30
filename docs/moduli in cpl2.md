# I moduli in cpl2

Questo manuale descrive i moduli di cpl2:

- cos'è un modulo e come si chiama;
- `import` e l'accesso qualificato;
- `from ... import`;
- i nomi locali (`local`);
- i moduli nativi (`time`, `file`, `math`, `socket`, `zip`, `os`...) e `builtin`;
- `thismodule`;
- come si trovano e si compilano i file;
- gli import circolari e gli errori.

Ogni esempio è stato eseguito: gli output e i messaggi riportati sono quelli reali.

---

## 1. Cos'è un modulo

**Ogni sorgente è un modulo.** `contatore.cpl`, compilato in `contatore.pcd`, è il modulo
`contatore`. Contiene tutto quello che si dichiara al suo livello: variabili, costanti, funzioni,
procedure, classi, enum, tipi (`type`) e i simboli dei moduli che importa.

- **Il programma principale** è anch'esso un modulo. Il suo nome è quello del file senza estensione:
  `./cpl2 dir/prog.pcd` → modulo `prog`. Il nome compare negli errori a runtime
  (`prog:12: ...`) e nella stampa (`<module prog>`).
- **Nomi con il punto.** Un modulo in una sottocartella ha il nome con il punto: `geo/forme.cpl` è
  `geo.forme`.
- **Livello del modulo.** Il codice scritto fuori da funzioni e classi è il **codice del modulo**:
  gira una volta, la prima volta che il modulo viene caricato.

---

## 2. `import`

```
-- geo/forme.cpl
? "carico geo.forme"
var int lati := 4
const float PI := 3.14159
func float area(float r)
  result := PI * r * r
end
class Quadrato
  var float lato := 1.0
  func float area()
    result := lato * lato
  end
end
enum colore rosso, verde
type array[float] misure
```

```
-- contatore.cpl
? "carico contatore"
var int n := 0
proc incr()
  n := n + 1
end
```

```
-- main.cpl
import geo.forme
import contatore
? geo.forme.lati, " ", geo.forme.area(1.0)
var geo.forme.Quadrato q := geo.forme.Quadrato()
? q.area(), " ", geo.forme.colore.verde
var geo.forme.misure m := [1, 2]
? m
geo.forme.lati := 6
? geo.forme.lati
contatore.incr()
contatore.incr()
? contatore.n
```

Output:

```
carico geo.forme
carico contatore
4 3.14159
1.0 colore.verde
[1.0,2.0]
6
2
```

### 2.1 Cosa fa `import`

1. **Trova e carica** il `.pcd` del modulo (sezione 7).
2. **Esegue il codice del modulo una sola volta**, nel suo contesto, la prima volta che un qualunque
   modulo lo importa. Gli import successivi, anche da altri moduli, trovano il modulo già pronto in una
   cache e non lo rieseguono.
3. **Aggiunge un simbolo** al modulo che importa, e il modulo si usa con **il nome scritto nell'`import`**:
   `import contatore` → `contatore`; `import geo.forme` → `geo.forme`. Il simbolo è una costante.

`import a, b.c` importa più moduli in una riga.

**I nomi con il punto.** `import geo.forme` crea un `geo` che contiene il modulo `forme`; un altro import dalla stessa cartella
aggiunge un modulo allo stesso `geo`:

```
import geo.forme
import geo.altro
? geo.Dict                       -- [altro,forme], in un ordine qualunque
? geo.forme.lati, " ", geo.altro
```

- `geo` contiene **solo quello che questo modulo ha importato**: è suo, un altro modulo ha il proprio. `geo.nonce` →
  `no module geo.nonce has been imported`.
- **Se c'è anche `geo.cpl`**, `import geo` e `import geo.forme`, in qualunque ordine, si sommano: `geo.x` è un nome del modulo `geo`,
  `geo.forme` il modulo nella cartella. Se il modulo `geo` ha già un suo nome `forme`, il secondo dei due import è un errore:
  `import geo.forme: module geo already has a name 'forme'`.
- Per un nome più corto si assegna il modulo a una variabile, `var any f := geo.forme`, o si prendono i nomi con `from`. Di una classe
  si può fare un alias: `type geo.forme.Quadrato Quadrato`.

### 2.2 Accesso qualificato

Attraverso il simbolo si raggiungono tutti i nomi del modulo:

| scrittura | significato |
|---|---|
| `geo.forme.lati` | legge la variabile del modulo |
| `geo.forme.lati := 6` | la **scrive**: il cambiamento è visto da tutti, il modulo è uno solo |
| `geo.forme.area(1.0)` | chiama una funzione del modulo |
| `geo.forme.Quadrato()` | crea un'istanza di una sua classe |
| `var geo.forme.Quadrato q`, `var geo.forme.misure m` | usa una sua classe o un suo tipo come tipo |
| `class Mia(geo.forme.Quadrato)` | deriva da una sua classe |
| `geo.forme.colore.verde` | un valore di una sua enum |

- **Costanti.** Le costanti e i nomi dichiarati di un modulo (funzioni, classi, enum, tipi, simboli di
  import) non si assegnano da fuori: `geo.forme.PI := 3.0` → `PI: a constant cannot be assigned`,
  `geo.forme.area := 1` → `area: a constant cannot be assigned`.
- **Nomi inesistenti.** Un nome che il modulo non ha è un errore: `geo.forme.nonce` → `nonce name not
  found`.

**Una costante è profonda.** `const` (anche `var ... const`) non solo impedisce di riassegnare il nome:
**congela il valore**, con tutto ciò che contiene (elementi di array e tuple, valori dei dict,
attributi delle istanze). Il congelamento è del valore, quindi vale da qualunque nome lo si raggiunga:

```
const array[int] primi := [2, 3, 5]
? primi[1], " ", primi.Len
var any alias := primi
alias.Append(7)
```

stampa `3 3` e si ferma con `m:4: Append: the value is constant and cannot be modified`. Gli errori
sono `array: the value is constant and cannot be modified` (`a[i] :=`, e `dict:`, `tuple:`), lo stesso
messaggio con il nome del metodo per `Append`, `Insert`, `Remove`, `Clear`, e `x: the instance is
constant and cannot be modified` per un attributo di un'istanza costante (anche scritto da un suo
metodo). Congelare è per sempre: `const any c := b` congela anche il valore di `b`. Per avere una copia
modificabile c'è `Clone()`, che copia in profondità e non congela (`var array[int] p2 :=
primi.Clone()`; per le istanze `docs/classi in cpl2.md` sezione 1.5). Numeri, stringhe, date,
funzioni, classi, moduli e `File` non hanno niente da congelare. Un array o un dict congelato **non si
marca** più: passato a un parametro `array[float]` resta com'è, e con `-c` un `[1, 2]` aperto vi viene
rifiutato (gli interi non si promuovono).

Un `.pcd` compilato prima di questa regola (p-code `0.0.2`) gira con il `const` superficiale di allora;
ricompilato (anche da `--jit`) ha il `const` profondo.

Non esiste `import *`. Un nome si nasconde a chi importa con `local` (sezione 2.5).

### 2.3 Le funzioni restano del loro modulo

Una funzione o una classe di un modulo vede **i nomi del modulo in cui è scritta**, da chiunque sia
chiamata. In `geo.forme.area` il nome `PI` è sempre il `PI` di `geo.forme`, anche se chi chiama ha un suo
`PI`. Lo stesso vale per i metodi di una classe importata, anche quando sono ereditati da una classe di
un altro modulo.

### 2.4 Dove si scrive `import`

- **Solo al livello del modulo.** Dentro una funzione, un metodo o un `try` è un errore di sintassi.
  Di solito si mette in testa al file, ma si può scrivere più avanti: il modulo viene caricato quando
  l'esecuzione arriva all'`import`.
- **Nomi unici.** Il simbolo è un nome come gli altri: un import con il nome di una variabile è l'errore `contatore: name already in context`. Anche
  importare due volte lo stesso modulo nello stesso file dà questo errore.

### 2.5 Nomi locali: `local`

`local` dopo una lista di `var`/`const`, o dopo i parametri di una func/proc, rende i nomi del modulo
raggiungibili **solo come nomi semplici**, dal codice del modulo stesso:

```
-- conto.cpl
var int saldo := 0 local
func int doppio(int x) local
  result := 2 * x
end
proc deposita(int n)
  saldo := saldo + doppio(n)       -- ammesso: nomi semplici
end
```

```
import conto
conto.deposita(5)
? conto.saldo                    -- errore: saldo is local to module conto
from conto import doppio         -- errore: doppio is local to module conto
```

- `q.x`, `q.x := v`, `q.f()`, `thismodule.x` e `from q import x` sono l'errore a runtime `x is local
  to module q`; `q.Dict` non elenca i nomi locali.
- `thismodule.x` su un nome che il compilatore sa locale è già l'errore di compilazione `'x' is local:
  use the bare name`.
- `local` si scrive solo al livello del modulo (fuori dai blocchi) e nel corpo di una classe
  (`docs/classi in cpl2.md`, sezione 8.3); altrove è l'errore di compilazione `'local' is allowed only
  at module level and in a class body`.

### 2.6 Moduli interni: `module local`

`local` nasconde un nome; `module local`, come prima istruzione del file, protegge un modulo intero. Serve a un
gruppo di moduli in una cartella, con una parte pubblica e una interna:

```
-- geo/base.cpl: interno
module local
class punto
  var float x, y
end
func int calcola(int n)
  result := n * 2
end
```

```
-- geo.cpl, accanto alla cartella geo/: la facciata
import geo.base
from geo.base import calcola       -- espone una func
type geo.base.punto punto          -- espone una classe
func punto nuovo()
  result := geo.base.punto()
end
```

```
-- main.cpl
import geo
? geo.calcola(4)                   -- 8
var geo.punto p := geo.nuovo()
? p                                -- <instance of geo.base.punto>
? geo.geo.base                     -- errore: base is local to module geo
import geo.base                    -- errore: module geo.base is local to geo
```

**Chi può importarlo.** Solo i moduli della stessa cartella e la **facciata**, il modulo che ha il nome della cartella e
le sta accanto:

| modulo interno | lo importa | |
|---|---|---|
| `geo/base` | `geo/api`, con `import base` | sì |
| `geo/base` | `geo`, con `import geo.base` | sì |
| `geo/base` | `main` | no |
| `geo/sub/x` | `geo/sub`, con `import sub.x` | sì |
| `geo/sub/x` | `geo/api`, `geo` | no: passano da `geo/sub` |

- **L'errore viene prima di eseguire il modulo**, anche se altri lo hanno già caricato. `verify` lo segnala senza eseguire
  (`import geo.base refuted`). Il compilatore non lo vede: compila un file alla volta.
- **Resta di chi lo importa**: in `geo` si scrive `geo.base.x`; da fuori non si raggiunge, neanche passando dal `geo` che sta dentro il
  modulo `geo`.
- **I valori possono uscire.** Un'istanza di una classe interna si può restituire e usare; per dichiarare una variabile di quel
  tipo la facciata deve esporre la classe con `type`. `Retrieve` rilegge le istanze delle classi interne.
- **Le prove del gruppo** si mettono nella cartella: `./cpl2 geo/prova` può importare `base`, perché la cartella è
  quella del programma. Per lo stesso motivo, un modulo interno accanto al programma è importabile da tutti i moduli di lì.
- Con la traduzione in C++ si scrive `module local native auto`.

È una protezione contro gli errori di architettura, non contro chi ha i sorgenti.

---

## 3. `from ... import`

`from contatore import n, incr` dichiara `n` e `incr` direttamente nel modulo che importa, senza il
simbolo `contatore`:

```
contatore.incr()       -- (contatore.n vale ora 2)
from contatore import n, incr
incr()
? n, " ", contatore.n      -- 2 3
n := 100
? contatore.n              -- 3
```

- **Copia, non legame.** Ogni nome è **una copia** del valore e del tipo dichiarato che aveva nel
  modulo **in quel momento**. Assegnare `n` non cambia `contatore.n`, e il contrario. Per seguire una
  variabile che cambia si usa l'accesso qualificato.
- **Funzioni e classi** copiate restano del loro modulo: `incr()` incrementa ancora `contatore.n`.
- **Costanti.** Una costante del modulo resta costante anche nella copia: `from geo.forme import PI`,
  poi `PI := 1.0` → `PI: a constant cannot be assigned`.
- **Caricamento.** Il modulo si carica come con `import` (una volta sola), ma il suo simbolo non viene
  aggiunto. Se serve anche quello, si scrivono tutte e due le righe.
- **Cosa si può copiare.** Solo nomi semplici, che il modulo dichiara (anche i simboli dei moduli che
  importa a sua volta). `from geo import forme` non importa un sottomodulo: cerca `geo.pcd`.
- **Errori:**
  - `from contatore: name 'nonce' not found`;
  - `name already in context`;
  - `import failed: <modulo>`.

  I nomi della lista aggiunti prima di quello che fallisce restano.

`as` e `*` non ci sono.

---

## 4. Moduli nativi

Alcuni moduli sono scritti in C++ dentro l'interprete. Si importano allo stesso modo, ma non hanno un
file:

| modulo | contenuto |
|---|---|
| `time` | la data e l'ora di adesso, le attese e i timer: `Date`, `ClockTime`, `DateTime`, `Seconds`, `Milliseconds`, `Sleep`, la classe `Timer` (sezione 4.11) |
| `file` | il tipo `file.File` (si scorre per righe: `for each str! riga in f`; `Open`, `Read` o `Next`, `ReadAll`, `Write`, `WriteLine`, `Eof`, `Close`, `Save`, `Retrieve`), il tipo `file.MemFile` (un file in memoria, sezione 4.2), `file.Open(nome, modo)`, `file.Exist(nome)`, `file.Size(nome)`, nomi e date dei file e il tipo `file.Pipe` (sezione 4.9) |
| `math` | le funzioni matematiche e le costanti `Pi`, `E`, `Inf` (sezione 4.1) |
| `param` | gli argomenti della riga di comando: `Args`, `Opt`, `Val`, `Param`, `Count`, `RunningProgram`, `WorkingPath` (sezione 4.7) |
| `socket` | le connessioni di rete: il tipo `socket.Socket`, `GetHost`, `GetHostByName`, `GetHostByAddr` (sezione 4.5) |
| `ipc` | usare gli oggetti di un altro programma: `Register`, `Object`, `Servers`, `Serve`, i tipi `ipc.Server` e `ipc.Proxy` (sezione 4.6) |
| `zip` | leggere e scrivere archivi zip: il tipo `zip.Zip`, `zip.Open`, `zip.Crc32` (sezione 4.8) |
| `os` | file, cartelle e programmi da lanciare: `Copy`, `Move`, `Delete`, `Dir`, `Md`, `Exec`, `Wait`... (sezione 4.9) |
| `term` | il terminale a schermo intero: `Open`, `Close`, `Key`, `Draw`, `Style`, `TextWidth`, `Fit`... (sezione 4.10) |

```
import time
? time.Milliseconds() >= 0          -- true
from time import Date
```

- Un modulo nativo **vince su un file con lo stesso nome**: `import time` non legge mai `time.pcd`. Un file `lib/time.cpl` si importa con
  `import lib.time`.
- Il nome non è riservato: chi non importa `term` può chiamare così una variabile, una func o una classe.
- I suoi nomi non si assegnano: `time.Date := 1` → `time: names of a native module cannot be assigned`.

**Dove si leggono le firme.** Nella cartella `nativi/` c'è un sorgente per ogni modulo interno:
`math.cpl`, `file.cpl`, `time.cpl` e `builtin.cpl`, che contiene le funzioni sempre visibili e i metodi di
`str`, `array`, `dict`, `tuple`, `date`, `datetime`, `clocktime` ed `error`. Dopo ogni firma un commento dice
che cosa fa, quali valori accettano i parametri e che cosa restituisce, con esempi ed errori:

```
builtin module math

func float Sqrt(float! x) pure not (x < 0) >> native
  -- La radice quadrata.
  --   x: un valore >= 0
  -- ritorna: un float >= 0
  -- esempio: math.Sqrt(2) -> 1.4142135623730951
  -- errore: math.Sqrt(-1) -> Sqrt: argument out of domain: -1.0
```

- `builtin module <nome>`, la prima istruzione, dice che il file **descrive** un modulo che sta già
  dentro l'interprete. Il compilatore lo controlla ma non scrive un `.pcd`, e `import math` non lo legge.
- `native` sta al posto del corpo: il codice è in C++. Vale anche per una costante, `const float Pi native`.
- Il file può contenere solo dichiarazioni: firme, costanti, alias `type` e classi di sole firme. In questi
  file, e solo qui, `class str` dichiara i metodi di un tipo del linguaggio.
- Un accessore si scrive con il suo vero nome: `get_Len()` è `s.Len`.
- I contratti nelle firme sono documentazione: `verify` non li usa.

Un sorgente normale di nome `math.cpl` si compila e si esegue, ma nessun `import` lo leggerà mai; il
compilatore lo segnala: `note: 'math' is a built-in module: import math never reads this file`.

### 4.1 Il modulo `math`

Le funzioni matematiche, **pure** (tranne `Rand` e `Randomize`): si chiamano anche in una func `pure`, in un `pre`/`post` e in una
legge (le funzioni di `time`, `file`, `socket`, `zip`, `os` e `term` (tranne `TextWidth` e `Fit`) invece no: `Milliseconds is not pure`).

| gruppo | nomi |
|---|---|
| costanti | `Pi` (anche `PI`), `E`, `Inf` (l'infinito: cpl2 non ha un letterale per scriverlo) |
| esponenziali | `Exp(x)`, `Ln(x)` (naturale), `Log(x, base := 10.0)`, `Log2(x)`, `Pow(base, exponent)` |
| potenze | `Sqr(x)` (il quadrato), `Sqrt(x)`, `Cbrt(x)`, `Hypot(x, y)`, `Power(base, exponent)` (come `Pow`, ma sempre `float`), `Root(base, exponent)` (`base` elevata a `1/exponent`) |
| trigonometria | `Sin`, `Cos`, `Tan`, `Arcsin`, `Arccos`, `Arctan`, `Arctan2(y, x)`, `ArcSin`, `ArcCos`, `ArcTan` (gli stessi, con i nomi del vecchio cpl), `Sinh`, `Cosh`, `Tanh` (radianti), `Radians(degrees)`, `Degrees(radians)` |
| numeri | `Abs(x)`, `Sign(x)`, `Min(a, b)`, `Max(a, b)`, `Clamp(x, low, high)`, `Gcd(a, b)`, `Lcm(a, b)` |
| verso `int` | `Floor(x)`, `Ceil(x)`, `Round(x)` (la metà lontano da zero), `Trunc(x)` |
| decimali | `Round(x, digits)`: un `float` con quei decimali; con `digits` negativo alle decine, alle centinaia |
| numeri casuali | `Rand(range)`: un `int` fra 0 e `range - 1`; `Randomize(seed)` ricomincia la serie |
| classificazione | `IsNan(x)`, `IsInf(x)`, `IsFinite(x)` |

```
import math

? math.Sqrt(2), " ", math.Pi
? math.Sqr(12), " ", math.Sqr(1.5), " ", math.Pow(2, 10), " ", math.Pow(2, -2)
? math.Round(2.5), " ", math.Floor(-2.5), " ", math.Trunc(-2.7)
? math.Abs(-7), " ", math.Max(3, 4.5), " ", math.Gcd(12, 18)
? math.Ln(0.0), " ", math.IsInf(math.Exp(1000.0))

func float area(float raggio) pure
  pre raggio >= 0.0
  result := math.Pi * math.Sqr(raggio)
end
? area(1)

? math.Sqrt(-1)
```

Output:

```
1.4142135623730951 3.141592653589793
144 2.25 1024 0.25
3 -3 -2
7 4.5 6
-inf true
3.141592653589793
m:15: Sqrt: argument out of domain: -1.0
```

(l'ultima riga è su stderr, e il programma esce con 1). Le regole:

- **Tipi.** Un argomento `int` si promuove a `float`. `Abs`, `Sqr`, `Min`, `Max`, `Clamp` con
  argomenti tutti `int` danno un `int`, e così `Pow` con esponente intero non negativo; un risultato
  fuori intervallo è `integer overflow`, come nell'aritmetica. `Sign`, `Floor`, `Ceil`, `Round`,
  `Trunc`, `Gcd`, `Lcm` danno sempre un `int`, `IsNan`/`IsInf`/`IsFinite` un `bool`, le altre un
  `float`. La firma lo dice: `<func int|float math.Pow(int|float! base, int|float! exponent) -- built-in>`.
- **Dominio.** Un risultato che non è un numero (`nan`) da argomenti che lo sono è l'errore
  `<Nome>: argument out of domain: <x>` (con più argomenti `arguments ... : <x>, <y>`):
  `Sqrt(-1)`, `Ln(-1.0)`, `Arcsin(2.0)`, `Pow(-8.0, 0.5)`, `Sin(math.Inf)`, `Log(x, 1.0)`. Un
  argomento `nan` dà `nan` senza errore.
- **Infinito.** Un risultato infinito segue IEEE come `1.0 / 0.0`: `Ln(0.0)` è `-inf`,
  `Exp(1000.0)` è `inf`.
- **Verso `int`.** `Floor`, `Ceil`, `Round`, `Trunc` di un `nan`, di un infinito o di un valore fuori
  da `int` sono `<Nome>: the value does not fit an int: <x>`; di un `int` restituiscono il valore.
- **`Round` con i decimali.** Si arrotondano le cifre che si vedono stampando il numero: `Round(2.675, 2)` è `2.68` e `Round(1.005, 2)` è
  `1.01`, anche se in memoria quei `float` sono un poco più piccoli. `Round(1234.5, -2)` è `1200.0`. Con `digits` il risultato è sempre un
  `float`, anche con `0`; senza, un `int`.
- **Numeri casuali.** Per un dado: `math.Rand(6) + 1`. `Rand(0)` è l'errore `Rand: range must be >= 1`. Ogni esecuzione parte da un punto diverso;
  `math.Randomize(42)` fa ripetere la stessa serie, utile per le prove. Non sono adatti a chiavi o parole d'ordine. Non essendo pure, le due
  funzioni non si chiamano in una func `pure`, in un `pre` o in una legge.
- I risultati sono quelli della libreria C del sistema: l'ultima cifra può cambiare fra piattaforme
  (`Cbrt(27.0)` può dare `3.0000000000000004`).
- **Dal vecchio cpl.** `Round`, `Rand` e `Randomize` erano nel modulo `builtin`, senza `math.` davanti: `from math import Round, Rand, Randomize` li
  rende uguali. Ci sono tutti i nomi del suo modulo `math`. Tre differenze: `Log(x)` è il logaritmo in base **10**, mentre nel
  vecchio cpl era quello naturale (in cpl2 `Ln(x)`, o `Log(x, math.E)`); `Sqr` di un `int` dà un `int` e non un `float`; gli argomenti sono
  obbligatori, mentre prima uno mancante valeva 0.

### 4.2 Salvare e rileggere valori: `Save`, `Retrieve`, `MemFile`

`f.Save(v)` scrive un valore in un file di testo aperto in scrittura, `f.Retrieve()` rilegge il valore
che comincia alla riga corrente di un file aperto in lettura. Il valore può essere un oggetto con i suoi
attributi, array, dizionari e tuple annidati: gli oggetti condivisi restano condivisi e i cicli si
rileggono. `file.MemFile` è un file in memoria: si usa come un `File` (ne è un sottotipo: si passa dove
serve un `File`) e in più ha `SetText(testo)`, che lo riempie e riporta la lettura all'inizio, e
`Text()`, che dà tutto il contenuto.

Con il modulo `geo`

```
class point
  var float x, y
end

class segmento
  var point a, b
  var array[str] note
end
```

il programma

```
import file
import geo

var geo.point p := geo.point()
p.x := 3
p.y := 4
var geo.segmento s := geo.segmento()
s.a := p
s.b := p                                 -- lo stesso punto due volte
s.note := ["primo", "a\b"]

var file.MemFile m := file.MemFile()
m.Save(s)
? m.Text()

var geo.segmento s2 := m.Retrieve()
? s2.a.x, " ", (s2.a = s2.b), " ", s2.note
```

stampa

```
i geo.segmento
a=i geo.point
x=3.0
y=4.0
I
b=O2
note=[
"primo
"a\\b
]
I
*--*

3.0 true [primo,a\b]
```

Su disco è lo stesso, e un file può contenere più valori e righe normali:

```
import file

var file.File f := file.File()
f.Open("dati.txt", "w")
f.Save({"nome": "Ada", "anni": 36})
f.WriteLine("fine")
f.Save([1, 2.5, #2026-12-20#])
f.Close()

f.Open("dati.txt")
var any d := f.Retrieve()
? d["nome"], " ", f.Read(), " ", f.Retrieve()      -- Ada fine [1,2.5,2026-12-20]
f.Close()
```

**Più valori che possono crescere: `SaveTerm`, `RetrieveTerm`.** `f.SaveTerm()` scrive la fine di un gruppo di valori, `f.RetrieveTerm()`
la legge. Quando la lettura è su quella riga `f.Retrieve(fallback)` restituisce `fallback` (`nil` se non c'è) e **non avanza**, tutte le
volte che lo si chiama. Così un programma nuovo, che legge un valore in più, rilegge anche i file scritti prima:

```
import file

var file.MemFile m := file.MemFile()
m.Save("Ada")                       -- la versione di ieri salvava solo il nome
m.SaveTerm()
m.Save("altro")

var any nome := m.Retrieve()
var any livello := m.Retrieve(1)    -- aggiunto oggi: nel file non c'è
m.RetrieveTerm()
? nome, " ", livello, " ", m.Retrieve()      -- Ada 1 altro
```

`RetrieveTerm` non salta i valori rimasti: un programma vecchio che legge un gruppo cresciuto si ferma con un errore. Senza `SaveTerm`, alla fine
del file `Retrieve` è un errore anche con un `fallback`.

**La versione del file: `SaveHeader`, `RetrieveHeader`, `QueryHeader`.** In testa a un file si può mettere una riga con un nome e una versione,
`* --- Magazzino Vers. 2.1` (la stessa del vecchio `cpl`):

```
import file

var file.MemFile m := file.MemFile()
m.SaveHeader("Magazzino", 2, 1)
m.Save([10, 20])

var str nome
var int major, minor
? m.QueryHeader(@nome, @major, @minor), " ", nome, " ", major, " ", minor      -- true Magazzino 2 1
? m.RetrieveHeader("Magazzino", 2, 3), " ", m.Retrieve()                       -- true [10,20]
```

- `SaveHeader(header := "Header", major := 1, minor := 0)` scrive la riga.
- `RetrieveHeader(header := "Header", major := 1, minor := 0, raiseerror := true)` la legge e controlla: il nome deve essere quello, e la
  versione del file quella indicata o una **precedente** (`major` minore, oppure uguale con `minor` non maggiore). Altrimenti è un errore, o
  `false` con `raiseerror := false`. La riga è letta in ogni caso.
- `QueryHeader(@header, @major, @minor)` guarda la **prima riga del file**, dovunque sia la lettura, senza spostarla. Dà `false`, e non tocca le
  variabili, se non è un'intestazione. Le variabili sono facoltative e devono essere dichiarate `str` e `int`.

**Il formato**: una riga per valore semplice, senza rientri, riconosciuto dal primo carattere; dopo ogni valore salvato una riga `*--*`,
che `Retrieve` controlla.

| valore | righe |
|---|---|
| `nil`, `true`, `false` | `nil`, `true`, `false` |
| numeri | cominciano con `+`, `-` o una cifra: `12`, `-7`; un `float` ha un `.` o un esponente (`2.5`, `-0.0`, `1e+36`); gli speciali sono `+inf`, `-inf`, `+nan` |
| stringhe | `"` e il testo, **senza** virgoletta di chiusura (gli spazi finali contano); `\n`, `\r`, `\\` per a capo, ritorno carrello, barra |
| date e ore | `#2026-12-20`, `#2026-12-20 10:30:00.250`, `#10:30:00`, senza `#` finale |
| enum | `e geo.colore.rosso` (di una classe: `e geo.C.colore.rosso`) |
| array | `[`, un valore per riga, `]`; vuoto `[]` |
| dizionari | `{`, per ogni voce la chiave (una stringa) e il valore, in ordine di chiave, `}`; vuoto `{}` |
| tuple | `|>`, un valore per riga, `>|`; vuota `||` |
| istanze | `i <modulo>.<classe>`, un attributo per riga in ordine alfabetico, `<nome>=<valore>` (il valore continua sulle righe seguenti), `I` |
| un oggetto già scritto | `O<n>`: istanze, array, dizionari e tuple sono numerati da 1 nell'ordine in cui il salvataggio li incontra |

| fine del valore | `*--*`, scritta da `Save` una volta per chiamata (non dopo i valori interni) |
| fine di un gruppo | `*----*`, scritta da `SaveTerm` |

**Rileggere un'istanza.** `Retrieve` crea l'istanza **senza** chiamare `Init`, esegue gli inizializzatori
degli attributi (`var int z := 7`), poi assegna gli attributi salvati con le regole di un'assegnazione:
un `int` diventa `float` in un attributo `float`, un array finisce marcato in un attributo
`array[str]`, e con `-c` un valore del tipo sbagliato è un errore. Un attributo che è nel file ma non
nella classe è un errore; uno che è nella classe ma non nel file tiene il valore dell'inizializzatore
(una classe può crescere dopo il salvataggio); con `-c`, se è un `T!` senza inizializzatore, è l'errore
`Retrieve: m.C: attribute y has no value`. Gli attributi `const` e quelli dentro un `with` di
classe si scrivono come in un inizializzatore. Gli invarianti di classe si controllano alla fine,
quando tutto il valore è stato letto.

**Attributi non scritti: `var default`.** Un attributo dichiarato `var default` non si scrive quando ha il valore vuoto del suo tipo,
così i file contengono solo ciò che è cambiato; rileggendo, riprende quel valore. `nil` è un altro valore e si scrive (`note=nil`),
e così `-0.0`.

```
import file

class Scheda
  var default int visite
  var default str autore
  var default array[str] note
  var int anno := 2026
end

var Scheda s := Scheda()
s.autore := "Ada"
var file.MemFile m := file.MemFile()
m.Save(s)
? m.Text()
```

stampa (nel programma `salva`)

```
i salva.Scheda
anno=2026
autore="Ada
I
*--*

```

`anno` si scrive sempre: `:= 2026` è un valore scelto dal programma, non quello vuoto del tipo. Un contenitore vuoto non scritto perde
la condivisione: due attributi `default` che erano **lo stesso** array vuoto, riletti, sono due array.

**Il modulo della classe.** Se il modulo di una classe (o di un enum) non è caricato, `Retrieve` lo
carica come un `import`, ed esegue il suo codice. Attenzione alle classi dichiarate nel **programma
principale**: il loro modulo ha il nome del file del programma (`salva.cpl` → `i salva.point`). Se lo
stesso programma rilegge, non succede niente; se lo rilegge **un altro programma**, `Retrieve` carica
`salva.pcd` come modulo e quindi riesegue tutto il programma `salva` (le sue stampe, i file che
scrive); se il programma viene rinominato, i file non si rileggono più. E una classe con lo stesso
nome nel programma che legge è un'altra classe. Le classi da salvare conviene metterle in un modulo.

Nel file c'è il **nome completo** del modulo (sezione 7.1), cercato dalla cartella del programma che legge: `i
geo.dati.punto` si rilegge da ogni programma che ha `geo/dati` nella sua cartella, chiunque chiami `Save` o
`Retrieve`. Un file più vecchio può avere un nome corto (`i dati.punto`): vale il modulo già caricato che finisce
con quel nome, e se sono più d'uno l'errore è `module dati is ambiguous: a.dati, b.dati`.

**I file del vecchio `cpl`.** `Retrieve` li legge, senza opzioni: riconosce un valore scritto da `cpl` dal carattere U+FFFC che lo precede
(cpl2 non lo scrive mai) e ne accetta le righe (`Im.C`, `Nil`, `True`, `'testo`, `L12`). `Save` scrive solo il formato di cpl2, che `cpl` non legge: per
convertire un file basta rileggerlo e salvarlo. Valgono le regole di sopra: la classe deve esistere, con lo stesso nome, lo stesso modulo e
gli stessi attributi. Inoltre:

- `cpl` non scrive gli attributi `const` né quelli rimasti al valore di default: prendono l'inizializzatore della classe di cpl2;
- una data o un'ora non valida diventa `nil`;
- una classe o un tipo salvati come valore sono l'errore `cannot read a class or a type: Cm.C`;
- i file scritti da `cpl` con l'opzione `ansi` non si leggono; le intestazioni sì, anche con il BOM davanti (cpl2 non lo scrive).

**Errori.**

| caso | messaggio |
|---|---|
| un valore che non si salva (funzioni, classi, tipi, moduli, errori, file, istanze di classi generiche) | `Save: cannot serialize <valore> at value[1]["f"]` (dove si trova nel valore; nel file non si scrive niente) |
| file chiuso o nel modo sbagliato | `Save: the file is not open for writing`, `Retrieve: the file is not open for reading` |
| niente da leggere | `Retrieve: end of file` |
| manca la fine del valore (un file troncato, o scritto da cpl2 prima del 2026-12-25: va aggiunta la riga) | `Retrieve: dati.txt:2: '*--*' expected at the end of the value` |
| intestazione sbagliata | `RetrieveHeader: dati.txt:1: wrong header: expected "Magazzino"`, `... wrong major version: 3, expected at most 2`, `... wrong minor version: 2.5, expected at most 2.1` |
| `RetrieveTerm` prima della fine del gruppo | `RetrieveTerm: dati.txt:7: '*----*' expected` |
| un errore nel testo | `Retrieve: dati.txt:3: <messaggio>` (per un `MemFile`: `Retrieve: MemFile:3: ...`): `invalid line: ?`, `unexpected end of file`, `reference to an object not read yet: O2`, `integer out of range: ...`, `invalid date: ...`, `geo.point has no attribute w`, `geo.cerchio not found`, un errore di tipo con `-c` |

Il `MemFile` ha tutti i metodi di `File`, in memoria: `MemFile()` nasce aperto in lettura e scrittura
(stampa `<MemFile rw>`), la scrittura aggiunge in fondo, la lettura parte dall'inizio; `Open(nome,
modo)` lavora in memoria (`"w"` svuota, `"a"` tiene il testo, `"r"` riporta la lettura all'inizio; il
nome serve solo alla stampa), `Close()` chiude tenendo il testo.

```
import file

proc scrivi(file.File f)                 -- accetta anche un MemFile
  f.WriteLine("ciao")
end

var file.MemFile m := file.MemFile()
scrivi(m)
? m, " ", (m is file.File), " ", m.Read()     -- <MemFile rw> true ciao
m.SetText("[" + Chr(10) + "1" + Chr(10) + "]" + Chr(10) + "*--*")
? m.Retrieve()                                -- [1]
```

**Scrivere.** `f.Write(testo)` scrive il testo e va a capo; `f.Write(testo, false)`, o `f.Write(testo, newline := false)`, non va a capo.
`f.WriteLine(testo)` va a capo sempre. Vale per `File`, `MemFile`, `file.Pipe` e `socket.Socket`, ed è la regola del vecchio cpl.

```
import file
var file.MemFile! m := file.MemFile()
m.Write("uno, ", false)
m.Write("due")
m.Write("tre")
? m.Read()
? m.Read()
```

```
uno, due
tre
```

Prima `Write` di `File` e `Socket` non andava a capo: un `.pcd` compilato allora (p-code fino a `0.0.3`) continua a non andare a capo;
ricompilandolo (anche con `--jit`) segue la regola nuova, e dove l'a capo non serve si aggiunge `false`.

**Gli stati di un file.** Un `File` e un `MemFile` hanno quattro stati, che si leggono con il punto e valgono come tipi:

| stato | vero quando |
|---|---|
| `f.Opened` | il file è aperto |
| `f.Closed` | il file è chiuso |
| `f.Readable` | è aperto in lettura (`"r"`, o un `MemFile` nuovo) |
| `f.Writable` | è aperto in scrittura (`"w"`, `"a"`, o un `MemFile` nuovo) |

Si usano con `state` e `switch state` (`docs/stati nelle classi.md` 7.1), e come tipi: `file.File.Readable`,
`file.MemFile.Opened`.

```
import file
proc mostra(file.File! f)
  switch state f
    case Closed
      ? "chiuso"
    case Readable
      ? "si legge: ", f.ReadAll()
    else
      ? "si scrive"
  end
end
proc stampa(file.File.Readable! f)
  ? f.ReadAll()
end
var file.File! f := file.File()
mostra(f)
var file.MemFile! m := file.MemFile()
m.Write("ciao", false)
? m.Opened, " ", m.Readable, " ", (m is file.File.Writable)
stampa(m)
m.Close()
try
  stampa(m)
catch (error e)
  ? e.Line(), ": ", e.Message()
end
try
  state m.Opened
catch (error e)
  ? e.Line(), ": ", e.Message()
end
```

Output (con `-c`):

```
chiuso
true true true
ciao
23: f: value <MemFile closed> is not compatible with type File.Readable!
28: state: m is not in state file.MemFile.Opened
```

`verify` segue lo stato dei file e segnala una lettura da un file chiuso o una seconda `Open` prima di eseguire
(`docs/verify in cpl2.md` 5.4).

### 4.3 `builtin`

Le funzioni sempre visibili (`At`, `Asc`, `Chr`, `Str`, `IntVal`, `FloatVal`, `Val`, `Max`, `Min`, `MakeDate`, `typecheck`, ...) stanno nel modulo
`builtin`. Non serve importarlo. La parola riservata `builtin` lo raggiunge anche quando un nome del
programma nasconde un built-in: `builtin.At("a", "casa")`. I nomi dei built-in non si possono
assegnare.

### 4.4 Moduli tuoi con parti in C++

Anche un modulo tuo può avere func e proc scritte in C++. La firma finisce con `native` e il codice sta in una
libreria accanto al `.pcd`, `testo.so` (`testo.dll` su Windows):

```
func int! contaVocali(str! s) pure >> result >= 0 native ...
```

Con `...` c'è anche un corpo cpl2 di riserva, usato quando la libreria manca. Con `native auto` il corpo si scrive
solo in cpl2 e il C++ lo ricava il compilatore. `module native auto`, come prima istruzione del file, lo fa per tutto il
modulo: func, proc e classi. Il modulo si importa come gli altri.
Come si scrive, si compila e si prova una libreria è in [`librerie native in cpl2.md`](<librerie native in cpl2.md>).

### 4.5 Il modulo `socket`

Con `import socket` due programmi si parlano, sulla stessa macchina o attraverso la rete (TCP, indirizzi IPv4), anche se uno non è scritto in
cpl2. Chi ascolta usa `Bind`, `Listen` e `Accept`, chi chiama usa `Connect`; poi tutti e due leggono e scrivono testo. Il manuale è
`docs/socket in cpl2.md`.

### 4.6 Il modulo `ipc`

Con `import ipc` un programma chiama i metodi degli oggetti di un altro programma, sulla stessa macchina: `ipc.Register("conto", Conto())` e
`ipc.Serve()` da una parte, `ipc.Object("conto").Versa(50)` dall'altra. Il manuale è `docs/ipc in cpl2.md`.

### 4.7 Il modulo `param`

Con `import param` un programma legge gli argomenti scritti nella riga di comando dopo il suo nome:

```sh
./cpl2 [opzioni dell'interprete] programma [argomenti del programma]
```

**Quello che segue il nome del programma è tutto suo**, anche un'opzione come `-c`: i controlli si accendono con
`./cpl2 -c conta`, mentre in `./cpl2 conta -c` l'opzione arriva a `conta`. Se nessun modulo importa `param`, gli argomenti non
servono a niente e alla fine l'interprete lo dice: `note: conta does not import param: its arguments are ignored: -c`.

Un programma che conta le righe dei file, `conta.cpl`:

```
import param
import file

var int! massimo := IntVal(param.Val("max"), 1000)
for each str! nome in param.Args() with nome.Left(1) <> "-"
  var file.File f := file.Open(nome)
  if f = nil
    ? nome, ": non si apre"
  else
    var int righe := 0
    while not f.Eof() and righe < massimo
      f.Read()
      righe := righe + 1
    end
    f.Close()
    ? nome, ": ", righe
    if param.Opt("v")
      ? "  da ", param.WorkingPath()
    end
  end
end
```

```sh
./cpl2 -c conta dati.txt manca.txt -max=2 -v
```

| funzione | risultato |
|---|---|
| `Args()` | un `array[str]` nuovo con gli argomenti, opzioni comprese; vuoto se non ce ne sono |
| `Opt(name)` | `true` se c'è l'opzione: `Opt("v")` trova `-v` e `--v`, `Opt("-v")` solo `-v` |
| `Val(name)` | il valore, sempre come testo: `5` per `-n=5`, `--n=5` e `-n5`; vuoto per `-n` da solo; `nil` se l'opzione manca |
| `Param(n, full := false)` | una parola della riga: `0` è l'interprete, `1` il programma, da `2` gli argomenti; `nil` se non c'è |
| `Count(full := false)` | quanti sono il programma e gli argomenti |
| `RunningProgram()` | il percorso dell'interprete |
| `WorkingPath()` | la cartella del programma, con la barra finale |

- `Param` e `Count` hanno i numeri del vecchio cpl. Saltano gli argomenti che cominciano con `-`, a meno di `full := true`. Nei programmi nuovi
  è più semplice `Args()`.
- Un numero si legge con `IntVal(param.Val("max"), 1000)`: vale 1000 sia quando l'opzione manca sia quando non è un numero.
- `-n 5`, con lo spazio, sono due argomenti: `Val("n")` è vuoto.
- `Val` cerca prima `-n` e `-n=...`, e solo dopo il valore attaccato: con `-output=x -o=y`, `Val("o")` è `y`. Ma se `-o` manca, `-output=x`
  sembra un `-o` con il valore `utput=x`: per le opzioni di una lettera conviene non averne altre, con un trattino solo, che cominciano allo stesso modo.
- Le funzioni sono pure, quindi si usano anche in un `pre` o in una func `pure`. Per `verify` gli argomenti sono ignoti: `Val` e `Param` possono dare
  `nil`.
- In una sessione interattiva gli argomenti si danno dopo il programma: `./cpl2 -i prog a b`.

### 4.8 Il modulo `zip`

Con `import zip` si leggono e si scrivono archivi zip. Qui c'è l'essenziale; il manuale è `docs/zip in cpl2.md`.

```
import zip
import file

var file.File! f := file.File()
f.Open("saluti.txt", "w")
f.WriteLine("ciao")
f.Close()

var zip.Zip! z := zip.Zip()
if z.Open("prova.zip", zip.CREATE_NEW_ZIP)
  z.CompressFile("saluti.txt")                    -- nell'archivio: saluti.txt
  z.CompressFile("saluti.txt", "it/buongiorno.txt")
  z.Close()
end

if z.Open("prova.zip")
  ? z.Dir()
  ? z["it/buongiorno.txt"].Read()                 -- in memoria, senza scrivere su disco
  if not z.ExtractFile("it/buonasera.txt", "sera.txt")
    ? z.Error
  end
  for each any g, str nome in z
    ? nome, ": ", g.ReadAll().Len
  end
  z.Close()
end
```

```
[saluti.txt,it/buongiorno.txt]
ciao
file 'it/buonasera.txt' not found
saluti.txt: 5
it/buongiorno.txt: 5
```

Uno `Zip` si apre in un modo, come un `File`:

| modo | costante | |
|---|---|---|
| `"r"` | `zip.EXTRACT_FROM_ZIP` | leggere; è quello che vale se il modo non c'è |
| `"w"` | `zip.CREATE_NEW_ZIP` | un archivio nuovo; se il file c'è si svuota |
| `"a"` | `zip.APPEND_TO_ZIP` | aggiungere a un archivio che c'è |
| `"x"` | `zip.CREATE_ZIP_AT_END` | un archivio nuovo in coda a un altro file |

`z.Open(...)` dà `false` se non riesce, con il motivo in `z.Error`; `zip.Open(...)` dà direttamente uno `Zip`, o `nil`. Gli stati sono quelli di un
file: `Opened`, `Closed`, `Readable`, `Writable`, anche come tipi (`zip.Zip.Readable`) e con `state` e `switch state`.

Per leggere:

| | |
|---|---|
| `Dir(files := true, dirs := false)` | i nomi; quello di una cartella finisce con `/` |
| `Has(nome)` | c'è? |
| `z[nome]` | il contenuto, come `file.MemFile` in lettura; se manca è un errore |
| `for each f, nome in z` | tutti i file nello stesso modo, senza le cartelle |
| `ExtractFile(nome, save_as, touch := false, crc32 := @c)` | estrae un file; senza `save_as` nella directory corrente, col solo nome |
| `OpenFile(nome, save_as)` | lo stesso, e dà il `file.File` aperto, o `nil` |
| `Extract(root := ".", files, keep_relative_path := true, touch := false, unsafe := false)` | tutto l'archivio, o i nomi di `files` |

Per scrivere:

| | |
|---|---|
| `CompressFile(nome, store_as, compression_level := -1)` | aggiunge un file; livello da 0 a 9 |
| `Compress(dir, filter := "*", files, recursive := true, ...)` | aggiunge una cartella: `z.Compress("doc", "*.md", prefix_path := "manuali")` |

- **Un file solo da un archivio grande** esce subito: si legge l'indice in fondo all'archivio e poi quel file, niente altro. Da un archivio di 460 MB con
  100.000 file ci sono voluti 6 ms, con l'archivio già nella memoria del sistema. L'indice si legge una volta per ogni apertura: per estrarne tanti, tieni aperto lo stesso `Zip`.
- **I dati si controllano.** Il file estratto compare solo se è integro; se non lo è, quello che c'era prima resta com'era.
- **Nomi pericolosi.** Un archivio può contenere nomi come `../../x` o `/etc/x`, che scriverebbero fuori dalla cartella scelta. `Extract` li salta, estrae gli
  altri e dà `false` (`unsafe name: ../../x`). Se ti fidi dell'archivio, `Extract("dove", unsafe := true)` li estrae: il nome si attacca a `dove`, e `..`
  sale davvero. `ExtractFile` con `save_as` li accetta sempre, perché la destinazione la scegli tu.
- `Extract` e `Compress` non si fermano al primo errore: danno `true` solo se è andato tutto bene, ed `Error` parla del primo che non è riuscito.
- `z[nome]` e il `for each` tengono in memoria il contenuto intero di un file: per uno enorme usa `ExtractFile`.
- Le maiuscole contano. In un nome cercato `\` vale `/`. Se due file hanno lo stesso nome vale l'ultimo.
- In scrittura l'archivio è completo solo dopo `Close`. Uno lasciato aperto si completa alla fine del programma, ma se il programma viene interrotto a metà
  l'archivio va perso, anche quello a cui si aggiungeva con `"a"`.
- `zip.Crc32(nome)` è il CRC di un file su disco, lo stesso numero che `ExtractFile` dà in `crc32`.

### 4.9 Il modulo `os`

Con `import os` si copiano e si cancellano file, si guarda nelle cartelle e si lanciano altri programmi. Qui c'è l'essenziale; il manuale è
`docs/os in cpl2.md`.

```
import os
import file

os.Md("lavoro")
var file.File! f := file.File()
f.Open("lavoro/a.txt", "w")
f.WriteLine("ciao")
f.Close()
os.Copy("lavoro/a.txt", "lavoro/b.txt")
? os.Dir("lavoro/*.txt")
if not os.Delete("lavoro/c.txt")
  ? os.Error()
end

var file.Pipe! p := file.Pipe()
if os.Exec(["wc", "-c", "lavoro/a.txt"], wait := true, output := p) = 0
  ? p.Read()
end
```

```
[a.txt,b.txt]
lavoro/c.txt: No such file or directory
5 lavoro/a.txt
```

- Quello che dipende dal sistema dà `false` o `nil`, e `os.Error()` dice perché.
- `os.Exec` prende un testo, che va alla shell, o un array con il programma e i suoi argomenti, che ci arrivano come sono: se un pezzo viene da fuori, usa
  l'array. Con `wait := true` dà il codice di uscita, senza dà subito il numero del processo, da passare a `os.Wait(pid)`.
- `input`, `output` ed `error` sono un `file.Pipe`, che `Exec` apre, o un `file.File` già aperto. Il `Pipe` con l'uscita di un programma può essere l'input del
  successivo. Un `Pipe` ha gli stati di un `File`, e si chiude prima di usarlo di nuovo.
- Nel modulo `file` ci sono anche `Path`, `Name`, `Ext` (le parti di un nome), `Time`, `SetTime`, `Touch` (la data), `Delete`, `Rename`, `ReadOnly`.
- `os.Cd(cartella)` cambia la cartella da cui partono i nomi relativi dei file; gli `import` continuano a trovare i moduli dove prima.

### 4.10 Il modulo `term`

Con `import term` il programma usa tutto lo schermo del terminale. Il manuale è `docs/term in cpl2.md`.

```
import term

if term.Open()
  var str! k := ""
  while k <> "esc"
    term.Draw(["Premi un tasto, esc per uscire", "ultimo: " + k])
    k := term.Key()
  end
  term.Close()
end
```

- `Draw` mostra un array di righe e scrive solo quello che è cambiato: a ogni giro si ridisegna tutto. Un secondo array dà gli stili, un carattere per
  carattere, definiti con `term.Style("t", fore := "yellow", bold := true)`.
- `Key` dà un carattere o il nome di un tasto (`enter`, `up`, `ctrl-s`, `resize`), e con `term.Open(mouse := true)` anche `click` e la rotella.
- `TextWidth` e `Fit` misurano e incolonnano un testo; sono `pure`.
- Il terminale torna com'era in ogni caso, anche dopo un errore. Quello che si stampa con `?` intanto compare dopo la chiusura.
- Per i database SQLite c'è la libreria `sqlite`, in `lib/sqlite.cpl`: `docs/sqlite in cpl2.md`.
- Per finestre, campi e pulsanti c'è la libreria `tui`, scritta in cpl2 in `lib/tui.cpl`: `docs/tui in cpl2.md`.

### 4.11 Il modulo `time`

| nome | cosa dà |
|---|---|
| `time.Date(utc := false)` | la data di oggi |
| `time.ClockTime(utc := false)` | l'ora, con i millisecondi |
| `time.DateTime(utc := false)` | data e ora |
| `time.Seconds()` | i secondi dal 1970-01-01, UTC |
| `time.Milliseconds()` | i millisecondi dall'avvio dell'interprete; non torna mai indietro, serve a misurare |
| `time.Sleep(milliseconds)` | ferma il programma |
| `time.Timer(interval := 0, once := false, at)` | un oggetto che emette l'evento `elapsed` a tempo |

Con `utc := false` l'ora è quella del computer. I calcoli su date e ore (`AddDays`, `SecondsTo`, `Format`...) sono metodi dei valori.

**I timer.** Si ascolta l'evento `elapsed` come ogni altro evento (`docs/eventi in cpl2.md`):

```cpl2
import time

class Battito
  var int! n := 0
  var time.Timer! t := time.Timer(100)
  proc batte() observer t.elapsed
    n := n + 1
    ? "battito ", n
    if n = 3
      t.Stop()
    end
  end
end

var Battito! b := Battito()
time.Sleep(600)
? b.t.Active()
```

```output
battito 1
battito 2
battito 3
false
```

- Un timer scatta **solo mentre il programma aspetta**: in `time.Sleep`, in `term.Key` (quindi durante `tui.Run`) e in `ipc.Serve`. Mai fra due
  istruzioni: una variabile non cambia sotto gli occhi di chi la sta usando. Durante un calcolo lungo si scatta in ritardo, e gli scatti
  persi diventano uno solo. `time.Sleep(0)` fa scattare quelli scaduti.
- `t.interval` si legge e si assegna, in millisecondi: assegnarlo fa ripartire il conto, `0` spegne, come `t.Stop()`. `t.Active()` dice se è acceso.
- `once := true` scatta una volta e si spegne; il suo osservatore può riaccenderlo con `t.interval := n`.
- `at` è l'ora del primo scatto, un `datetime` o un `clocktime`: `time.Timer(at := #18:30#)`. Un `clocktime` già passato vale per domani, un
  `datetime` già passato scatta alla prima attesa. Dopo si continua ogni `interval`, se c'è.
- Finché il suo osservatore lavora un timer non scatta di nuovo, anche se l'osservatore aspetta. Gli altri sì.
- Un timer acceso resta vivo anche se nessuna variabile lo tiene, e con lui chi lo osserva: si spegne con `Stop()`. La fine del programma non lo aspetta.
- Un errore in un osservatore arriva a chi stava aspettando; il timer resta acceso.
- `t.Fire()` emette `elapsed` subito: serve alle prove. Una copia (`Clone`) e un timer riletto con `Retrieve` sono spenti.
- Con un timer nel programma `verify` tratta `time.Sleep` e `term.Key` come codice che non vede; senza, sa che non cambiano niente.

| errore | messaggio |
|---|---|
| un'attesa negativa | `Sleep: milliseconds is negative` |
| un intervallo negativo | `Timer: interval is negative` |

---

## 5. `thismodule`

`thismodule` è il modulo **in cui il codice è scritto**, come valore:

```
? thismodule        -- <module main>
```

Serve a raggiungere un nome del modulo nascosto da un parametro, da una variabile locale o da un
attributo dell'istanza:

```
var int x := 1
proc p(int x)
  thismodule.x := x      -- scrive la x del modulo, non il parametro
end
```

- **Lessicale.** In una funzione importata da un altro modulo, `thismodule` è il modulo della funzione,
  non quello di chi chiama.
- **`this` fuori dalle classi.** Al livello del modulo e nelle sue funzioni `this` vale come
  `thismodule`.

---

## 6. Nomi del modulo e classi

Una classe **blocca** i nomi del modulo che i suoi metodi usano: nessuna classe della gerarchia, anche
in un altro modulo, può avere un membro con quel nome (`name 'x' is blocked by class m.A`). Vedi
`docs/classi in cpl2.md`, sezione 1.4. I nomi usati solo come `thismodule.x` non bloccano niente.

---

## 7. Dove si trovano i moduli e come si compilano

### 7.1 Il percorso

`import geo.forme` cerca il file `geo/forme.pcd`: i punti diventano separatori di cartella e si aggiunge
`.pcd`. La ricerca parte dalla **cartella del modulo che contiene l'`import`**, non dalla cartella
corrente. Quindi `./cpl2 mod/main` trova `mod/contatore.pcd` e `mod/geo/forme.pcd` da qualunque
cartella lo si lanci.

I moduli nativi (`time`, `file`, `math`, `socket`, `zip`, `os`...) vengono prima di un file con lo stesso nome, da ogni cartella.
Un file `geo/math.cpl` si importa da fuori, con `import geo.math`.

**Il nome completo.** Ogni modulo ha un nome solo: il percorso dalla cartella del programma, con i punti.
`geo/base.cpl` è `geo.base` anche per `geo/api.cpl`, che lo importa scrivendo `import base`. Ne segue che:

- un file si esegue **una volta sola** e le sue variabili sono le stesse per tutti, comunque lo si importi;
- due file con lo stesso nome in cartelle diverse sono **due moduli**: se `a/uno` e `b/due` fanno
  `import util`, ognuno riceve l'`util` della sua cartella;
- errori, `e.Module()` e stampe mostrano il nome completo: `geo.base:3: ...`, `<module geo.base>`,
  `<instance of geo.base.punto>`. Solo `import failed: base` riporta il nome scritto nell'`import`.

Nel codice si usa il nome scritto nell'`import`: dopo `import base`, in `geo/api` si scrive `base.x`.

**La libreria e `--path`.** Se la cartella del modulo che importa non ha il file, la ricerca prosegue, nell'ordine:

1. nelle cartelle date con `--path` (`-p`), una per volta e nell'ordine in cui sono scritte;
2. nella cartella `lib` accanto all'interprete, se c'è.

```sh
./cpl2 -p ../comuni -p /opt/ditta main  # prima del programma: quello che lo segue è suo
```

- Il nome completo parte dalla cartella in cui il modulo si è trovato: `lib/tui/lista.pcd` è `tui.lista`, senza niente davanti. Il
  file di `Save` contiene quel nome, e `Retrieve` cerca nelle stesse cartelle.
- Un modulo della libreria cerca prima accanto a sé: `lib/tui` che importa `util` trova `lib/util`, non quello del programma.
- La ricerca si ferma alla prima cartella che ha il `.pcd` **o** il `.cpl`. Con il solo `.cpl`, senza `--jit`, l'import fallisce: non si
  passa in silenzio alla libreria al posto di un modulo che ci si è scordati di compilare.
- Due file diversi con lo stesso nome completo, in cartelle di ricerca diverse, non possono stare nello stesso programma. Lo stesso file
  raggiunto per due strade è un modulo solo, con il primo nome.
- Le cartelle di `--path` sono relative a dove si lancia l'interprete, anche dopo `os.Cd`.
- L'interprete trova `lib` e `cpl2-comp` accanto al proprio file vero, anche lanciato dal `PATH` o da un collegamento.
- `verify` ed `elaborate` hanno la stessa opzione e trovano gli stessi moduli.
- Un `module local` che sta direttamente in `lib` lo importano solo i moduli di quella cartella.

| errore | messaggio |
|---|---|
| il modulo non è in nessuna cartella | `cannot open p-code file: p/manca.pcd (nor /opt/cpl2/lib/manca.pcd)`, poi `import failed: manca` |
| due file con lo stesso nome | `module tui is already loaded from p/tui.pcd, cannot load /opt/cpl2/lib/tui.pcd` |
| una cartella di `--path` che non c'è | `path not found: comuin`, prima di eseguire |

### 7.2 Compilare

Ogni modulo è compilato a parte (un `.pcd` per ogni `.cpl`):

```sh
./cpl2-comp main.cpl geo/forme.cpl contatore.cpl
./cpl2 main
```

Con `--jit` l'interprete compila da solo ogni `.cpl` più recente del suo `.pcd`, o senza `.pcd`: il
programma e ogni modulo che un `import` carica da file.

```sh
./cpl2 --jit main  # compila main, geo/forme e contatore se servono
```

Un modulo che non compila fa fallire l'import (`jit: compilation of x.cpl failed`, poi `import failed:
x`). `runtest` usa `--jit`, quindi i moduli importati dai test si compilano da soli.

Anche `verify` legge i `.pcd` dei moduli importati, trovati nello stesso modo (ma non li compila:
un `.pcd` vecchio si usa com'è, con una nota su stderr). Con quelli risolve le chiamate `q.f(x)` e
controlla i nomi `q.x` e `from q import x`; un modulo che manca è l'obbligo `import q refuted`
(`docs/verify in cpl2.md`, sezione 5.4).

### 7.3 Moduli e prestazioni

L'accesso qualificato (`geo.forme.lati`) usa una cache in linea nel p-code: la prima volta si cerca il nome,
le successive si va diretti alla sua posizione.

---

## 8. Import circolari

Un modulo è messo nella cache **prima** di eseguire il suo codice. Quindi un import circolare non
ricorre all'infinito: trova il modulo **a metà**, con i nomi dichiarati fino a quel punto.

```
-- ca.cpl                          -- cb.cpl
? "inizio ca"                      ? "inizio cb"
var int x := 1                     import ca
import cb                          var int y := 2
? "fine ca, cb.y = ", cb.y         ? "cb vede ca.x = ", ca.x
```

`./cpl2 ca` stampa:

```
inizio ca
inizio cb
cb vede ca.x = 1
fine ca, cb.y = 2
```

Se `ca` dichiarasse `x` **dopo** `import cb`, `cb` non lo troverebbe (`x name not found`). Un modulo che
importa sé stesso trova sé stesso, senza rieseguirsi. Conviene evitare i cicli, o tenere le
dichiarazioni prima degli `import`.

Anche il programma principale è in cache: un modulo che lo importa trova il programma, senza rieseguirlo. Se
si chiama come un modulo nativo (`time.pcd`), il suo `import time` trova il modulo nativo.

---

## 9. Errori

| situazione | errore |
|---|---|
| il file del modulo non c'è | `cannot open p-code file: manca.pcd`, poi `import failed: manca` |
| il simbolo esiste già | `contatore: name already in context` |
| un nome che il modulo non ha | `nonce name not found` |
| assegnare una costante o un nome dichiarato di un altro modulo | `PI: a constant cannot be assigned` |
| `from` con un nome che non c'è | `from contatore: name 'nonce' not found` |
| assegnare un nome di un modulo nativo | `time: names of a native module cannot be assigned` |
| `import` dentro una funzione o un `try` | errore di sintassi |
| importare da fuori un modulo interno (2.6) | `module geo.base is local to geo` |
| `module local` dopo un'altra istruzione | `'module local' must be the first statement` (compilazione) |

Un errore durante il codice di un modulo importato è riportato con il nome e la riga di **quel**
modulo (`geo.forme:7: ...`).

---

## 10. Il modulo nella sessione interattiva

`./cpl2 -i` lavora in un modulo vuoto di nome `stdin`. `./cpl2 -i prog` lavora nel modulo
`prog`, dopo averlo eseguito. Gli `import` della sessione si cercano nella cartella del programma (o
nella cartella corrente).

---

## 11. Cosa non c'è ancora

- `from m import x as y`, `from m import *`.
- Nel modulo `socket`: IPv6, UDP, connessioni cifrate, aspettare più socket insieme, servire più clienti nello stesso momento.
- Nel modulo `param`: le opzioni dichiarate, con l'aiuto generato; un codice di uscita scelto dal programma.
- Nel modulo `ipc`: altre macchine, più chiamate servite nello stesso momento, chiamate che non aspettano la risposta, un `Proxy` come argomento.
- Nel modulo `zip`: archivi con password, aggiungere un testo senza passare da un file, togliere o sostituire un file, permessi e
  collegamenti di Unix. I nomi non UTF-8 dei vecchi archivi restano byte per byte come sono.
- Nel modulo `os`: fermare un programma lanciato, le variabili di ambiente, cancellare una cartella con il suo contenuto.
- Nel modulo `term`: finestre e controlli pronti, il testo incollato come un pezzo solo, più di 16 colori.
- Serializzazione: le istanze di classi generiche, una forma propria di una classe (`ToData`/`FromData`),
  attributi mai salvati (`var default` esclude solo il valore vuoto), il tipo dei contenitori marcati nel file, `file.Save(v, nome)`.
- Nelle func `native` scritte a mano: array, dizionari, date e istanze come parametri, metodi. In `native auto` ci sono.
- Un'interfaccia dichiarata del modulo, da compilare e verificare contro i moduli importati, senza
  rileggerli.
- `verify` fra moduli: le generiche, gli stati, gli invarianti e gli attributi delle classi di altri
  moduli; i moduli letti non si verificano (si verificano a parte, `./cpl2-verify q`).
- Un `import` dalla cartella superiore.
- Per un modulo interno, un elenco di chi può importarlo (oggi: la sua cartella e la facciata).
- In una funzione pura la lettura delle variabili di un altro modulo con `q.x` non è controllata.
- Nella sessione interattiva il compilatore non vede i pezzi precedenti: una variabile di blocco con il
  nome di una variabile di un pezzo precedente la nasconde senza errore.
- Costanti: un modo di congelare un valore senza dichiarare una costante (un `Freeze()`), i parametri
  `const`; `verify` controlla il congelamento (obbligo `modifiable`), ma non quello di un contenitore
  dentro un'istanza costante.
