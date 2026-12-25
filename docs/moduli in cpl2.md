# I moduli in cpl2

Questo manuale descrive i moduli di cpl2:

- cos'è un modulo e come si chiama;
- `import` e l'accesso qualificato;
- `from ... import`;
- i nomi locali (`local`);
- i moduli nativi (`time`, `file`, `math`, `socket`) e `builtin`;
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
  `./interpreter dir/prog.pcd` → modulo `prog`. Il nome compare negli errori a runtime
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
? forme.lati, " ", forme.area(1.0)
var forme.Quadrato q := forme.Quadrato()
? q.area(), " ", forme.colore.verde
var forme.misure m := [1, 2]
? m
forme.lati := 6
? forme.lati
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
3. **Aggiunge un simbolo** al modulo che importa, con il nome dell'**ultimo componente**:
   `import geo.forme` → `forme`; `import contatore` → `contatore`. Il simbolo vale il modulo stesso, ed
   è una costante.

`import a, b.c` importa più moduli in una riga.

### 2.2 Accesso qualificato

Attraverso il simbolo si raggiungono tutti i nomi del modulo:

| scrittura | significato |
|---|---|
| `forme.lati` | legge la variabile del modulo |
| `forme.lati := 6` | la **scrive**: il cambiamento è visto da tutti, il modulo è uno solo |
| `forme.area(1.0)` | chiama una funzione del modulo |
| `forme.Quadrato()` | crea un'istanza di una sua classe |
| `var forme.Quadrato q`, `var forme.misure m` | usa una sua classe o un suo tipo come tipo |
| `class Mia(forme.Quadrato)` | deriva da una sua classe |
| `forme.colore.verde` | un valore di una sua enum |

- **Costanti.** Le costanti e i nomi dichiarati di un modulo (funzioni, classi, enum, tipi, simboli di
  import) non si assegnano da fuori: `forme.PI := 3.0` → `PI: a constant cannot be assigned`,
  `forme.area := 1` → `area: a constant cannot be assigned`.
- **Nomi inesistenti.** Un nome che il modulo non ha è un errore: `forme.nonce` → `nonce name not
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
chiamata. In `forme.area` il nome `PI` è sempre il `PI` di `geo.forme`, anche se chi chiama ha un suo
`PI`. Lo stesso vale per i metodi di una classe importata, anche quando sono ereditati da una classe di
un altro modulo.

### 2.4 Dove si scrive `import`

- **Solo al livello del modulo.** Dentro una funzione, un metodo o un `try` è un errore di sintassi.
  Di solito si mette in testa al file, ma si può scrivere più avanti: il modulo viene caricato quando
  l'esecuzione arriva all'`import`.
- **Nomi unici.** Il simbolo è un nome come gli altri: due import con lo stesso ultimo componente, o un
  import con il nome di una variabile, sono l'errore `contatore: name already in context`. Anche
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
type base.punto punto              -- espone una classe
func punto nuovo()
  result := base.punto()
end
```

```
-- main.cpl
import geo
? geo.calcola(4)                   -- 8
var geo.punto p := geo.nuovo()
? p                                -- <instance of geo.base.punto>
? geo.base                         -- errore: base is local to module geo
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
- **Il simbolo è `local` da solo**: in `geo` si scrive `base.x`, da fuori `geo.base` e `from geo import base` sono errori.
- **I valori possono uscire.** Un'istanza di una classe interna si può restituire e usare; per dichiarare una variabile di quel
  tipo la facciata deve esporre la classe con `type`. `Retrieve` rilegge le istanze delle classi interne.
- **Le prove del gruppo** si mettono nella cartella: `./interpreter geo/prova` può importare `base`, perché la cartella è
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
| `time` | `time.Date(utc := false)`: la data di oggi; `time.Milliseconds()`: millisecondi dall'avvio |
| `file` | il tipo `file.File` (`Open`, `Read`, `ReadAll`, `Write`, `WriteLine`, `Eof`, `Close`, `Save`, `Retrieve`), il tipo `file.MemFile` (un file in memoria, sezione 4.2), `file.Open(nome, modo)`, `file.Exist(nome)`, `file.Size(nome)` |
| `math` | le funzioni matematiche e le costanti `Pi`, `E`, `Inf` (sezione 4.1) |
| `socket` | le connessioni di rete: il tipo `socket.Socket`, `GetHost`, `GetHostByName`, `GetHostByAddr` (sezione 4.5) |
| `ipc` | usare gli oggetti di un altro programma: `Register`, `Object`, `Servers`, `Serve`, i tipi `ipc.Server` e `ipc.Proxy` (sezione 4.6) |

```
import time
? time.Milliseconds() >= 0          -- true
from time import Date
```

- Un modulo nativo **vince su un file con lo stesso nome**: `import time` non legge mai `time.pcd`.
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

Le funzioni matematiche, **pure**: si chiamano anche in una func `pure`, in un `pre`/`post` e in una
legge (le funzioni di `time`, `file` e `socket` invece no: `Milliseconds is not pure`).

| gruppo | nomi |
|---|---|
| costanti | `Pi`, `E`, `Inf` (l'infinito: cpl2 non ha un letterale per scriverlo) |
| esponenziali | `Exp(x)`, `Ln(x)` (naturale), `Log(x, base := 10.0)`, `Log2(x)`, `Pow(base, exponent)` |
| potenze | `Sqr(x)` (il quadrato), `Sqrt(x)`, `Cbrt(x)`, `Hypot(x, y)` |
| trigonometria | `Sin`, `Cos`, `Tan`, `Arcsin`, `Arccos`, `Arctan`, `Arctan2(y, x)`, `Sinh`, `Cosh`, `Tanh` (radianti), `Radians(degrees)`, `Degrees(radians)` |
| numeri | `Abs(x)`, `Sign(x)`, `Min(a, b)`, `Max(a, b)`, `Clamp(x, low, high)`, `Gcd(a, b)`, `Lcm(a, b)` |
| verso `int` | `Floor(x)`, `Ceil(x)`, `Round(x)` (la metà lontano da zero), `Trunc(x)` |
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
- I risultati sono quelli della libreria C del sistema: l'ultima cifra può cambiare fra piattaforme
  (`Cbrt(27.0)` può dare `3.0000000000000004`).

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
(una classe può crescere dopo il salvataggio). Gli attributi `const` e quelli dentro un `with` di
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
m.Write("ciao")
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

Le funzioni sempre visibili (`At`, `Asc`, `Chr`, `Str`, `MakeDate`, `typecheck`, ...) stanno nel modulo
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

Con `import socket` due programmi si parlano, sulla stessa macchina o attraverso la rete (TCP, indirizzi IPv4). Uno **ascolta**, l'altro
**chiama**. Il primo, `server.cpl`:

```
import socket

class Contatore
  var int! n := 0
  proc Conta()
    n := n + 1
  end
end

-- le domande di un cliente, fino a quando chiude
proc servi(socket.Socket.Connected! c, Contatore! k)
  var str m := c.Recv()
  while m <> nil
    k.Conta()
    c.Send("hai detto " + m.Upper())
    m := c.Recv()
  end
end

var socket.Socket! s := socket.Socket()
if not s.Bind(50001) or not s.Listen(10)
  raise("non posso ascoltare: " + s.Error)
end
var Contatore! k := Contatore()
for int i := 1 to 2                      -- un vero server avrebbe while true
  var socket.Socket c := s.Accept()
  if c <> nil
    ? "chiama ", c.Addr
    servi(c, k)
    c.Close()
  end
end
? "messaggi: ", k.n
s.Close()
```

Il secondo, `cliente.cpl`:

```
import socket
var socket.Socket! c := socket.Socket()
if c.Connect("localhost", 50001)
  c.Send("ciao")
  c.Send("a domani")
  ? c.Recv()
  ? c.Recv()
  c.Close()
else
  ? "il server non risponde: ", c.Error
end
```

Se il server non è partito il cliente stampa `il server non risponde: Connection refused` (la frase è del sistema). Con il server avviato in
un'altra finestra e il cliente eseguito due volte:

```
hai detto CIAO
hai detto A DOMANI
```

e il server stampa:

```
chiama 127.0.0.1
chiama 127.0.0.1
messaggi: 4
```

**Gli stati.** Un socket è sempre in uno solo di quattro stati, che si leggono con il punto (`s.Closed`) e valgono come tipi
(`socket.Socket.Connected`), con `state` e con `switch state`:

| stato | ci si arriva con | che cosa si può fare |
|---|---|---|
| `Closed` | `socket.Socket()`, `Close()` | `Bind(port := 50001, address := "127.0.0.1")`, `Connect(server, port := 50001)` |
| `Bound` | `Bind` | `Listen(conn := 1)`: `conn` chiamate possono aspettare |
| `Listening` | `Listen` | `Accept()`: un socket nuovo, connesso con chi chiama |
| `Connected` | `Connect`, `Accept` | leggere e scrivere |

`Close()` e `SetTimeout` si possono usare sempre. Un socket dimenticato aperto si chiude da solo, come un file.

**Due specie di errore.** Usare un socket nello stato sbagliato è un errore del programma, e lo ferma. Quello che dipende dalla rete si
guarda nel risultato: `Bind`, `Listen`, `Connect`, `Send` e `Write` danno `false`, `Accept` e le letture danno `nil`, e `s.Error` dice perché.

```
import socket
var socket.Socket! c := socket.Socket()
? c.Connect("127.0.0.1", 1), " ", c.Closed
try
  c.Send("ciao")
catch (error e)
  ? e.Line(), ": ", e.Message()
end
var socket.Socket! s := socket.Socket()
s.Bind(0)
s.Listen()
? s
? s.SetTimeout(20), " ", s.Accept(), " ", s.TimedOut, " ", s.Error
```

Output (la porta cambia ogni volta):

```
false true
5: Send: the socket is not connected
<Socket listening 127.0.0.1:37331>
nil nil true timed out
```

**Chi può chiamare.** Senza indirizzo `Bind` ascolta solo questa macchina. Per farsi chiamare dalla rete bisogna scriverlo:
`s.Bind(50001, "0.0.0.0")`. Quello che passa non è cifrato e chiunque raggiunga la porta può chiamare: chi è, e che cosa può fare, lo deve
controllare il programma. Con la porta `0` ne sceglie una libera il sistema, e la dice `s.Port`. `c.Addr` è l'indirizzo dell'altro.

**Messaggi e testo.** Una connessione porta byte uno dopo l'altro, senza divisioni.

| scrivere | leggere | come si divide |
|---|---|---|
| `Send(testo)` | `Recv()`, `Recv(len)` | in messaggi: `Send` aggiunge un byte 0, `Recv` ne dà sempre uno intero (al massimo `len` caratteri; il resto si perde) |
| `Write(testo)` | `ReadLine()`, `Read(n)`, `ReadAll()` | come vuole il programma: una riga, `n` byte, tutto fino alla chiusura |

`Send` e `Recv` sono quelli del vecchio cpl. `Write` e le letture a righe servono per parlare con altri programmi, per esempio un server web.
Tutte le letture danno `nil` quando l'altro lato ha chiuso e non c'è più niente; allora `s.Error` è `""`. Se invece la connessione si è
interrotta, `s.Error` lo dice. Il socket resta `Connected` finché non lo si chiude: la fine si vede dalla lettura.
Un messaggio o una riga oltre 16 MB è un errore (`Recv: the message is too long`): se no chi sta dall'altra parte potrebbe riempire la memoria.

**Non aspettare per sempre.** `Accept`, `Connect`, le letture e le scritture aspettano finché serve. `s.SetTimeout(2000)` mette un limite di
due secondi a ogni operazione; un socket dato da `Accept` lo eredita. Dopo, `s.TimedOut` dice se l'ultima è scaduta. Una lettura scaduta
si può ripetere senza perdere niente; dopo una scrittura scaduta la connessione non si usa più, perché l'altro ha ricevuto solo
un pezzo. La ricerca di un nome (`Connect("nome", ...)`) non rispetta il limite: con un indirizzo il problema non c'è.

Il programma fa una cosa alla volta: mentre serve un cliente, gli altri aspettano.

`socket.GetHost()` è il nome di questa macchina, `socket.GetHostByName(nome)` l'indirizzo di una macchina, `socket.GetHostByAddr(indirizzo)`
il suo nome; `nil` se non si trova.

Un socket non si salva con `Save`, e `Clone` non lo copia: la copia di un array ha gli stessi socket. `verify` segue gli stati
(`docs/verify in cpl2.md` 5.4). Tutte le firme, con gli esempi, sono in `nativi/socket.cpl`.

### 4.6 Il modulo `ipc`

Con `import ipc` un programma usa gli oggetti di un altro programma, sulla stessa macchina, come se fossero suoi. Chi offre un oggetto lo
**registra** con un nome e **serve** le chiamate; chi lo usa lo cerca per nome. Il primo, `banca.cpl`:

```
import ipc

class Conto
  var int! saldo := 0
  func int! Versa(int! n) n > 0 >>
    saldo := saldo + n
    result := saldo
  end
  proc Preleva(int! n)
    if n > saldo
      raise(n - saldo, "fondi insufficienti")
    end
    saldo := saldo - n
  end
end

class Portone
  proc Chiudi()
    ? "chiudo"
    conto.Unregister()
    portone.Unregister()
  end
end

var ipc.Server conto := ipc.Register("conto", Conto())
var ipc.Server portone := ipc.Register("portone", Portone())
if conto = nil or portone = nil
  raise("la banca è già aperta")
end
? "chiamate servite: ", ipc.Serve()
```

Il secondo, `cliente.cpl`:

```
import ipc
var ipc.Proxy c := ipc.Object("conto")
if c = nil
  ? "la banca è chiusa"
else
  ? c.Versa(50), " ", c.Versa(n := 5)
  try
    c.Preleva(100)
  catch (error e)
    ? e.Line(), ": ", e.Message(), ", mancano ", e.Value()
  end
  ipc.Object("portone").Chiudi()
  try
    c.Versa(1)
  catch (error e)
    ? e.Line(), ": ", e.Message()
  end
end
```

Da solo il cliente stampa `la banca è chiusa`. Con la banca avviata in un'altra finestra:

```
50 55
8: fondi insufficienti, mancano 45
14: ipc: conto: the server is closed
```

e la banca stampa:

```
chiudo
chiamate servite: 4
```

**Offrire.** `ipc.Register(nome, oggetto, group := "")` dà un `ipc.Server`, o `nil` se il nome è già usato. L'oggetto deve essere l'istanza di una
classe. Resta offerto fino a `s.Unregister()` o alla fine del programma, comunque finisca, anche se il `Server` non si conserva in una
variabile. Un programma può offrire quanti oggetti vuole. `s.Name` e `s.Group` sono il nome e il gruppo.

**Servire.** Una sola `ipc.Serve()` risponde alle chiamate a tutti gli oggetti registrati, una alla volta, e finisce quando non ne resta nessuno.
Serve ai programmi che altrimenti finirebbero. Il risultato è il numero di chiamate servite.

| | quando finisce |
|---|---|
| `ipc.Serve()` | quando tutti i server sono stati tolti |
| `ipc.Serve(2000)` | anche dopo 2 secondi |
| `ipc.Serve(0)` | subito, dopo aver servito le chiamate già arrivate: da mettere ogni tanto in un calcolo lungo |

**Usare.** `ipc.Object(nome)` dà un `ipc.Proxy`, o `nil` se il server non c'è. Su un `Proxy` si chiamano i metodi dell'oggetto vero, anche
ereditati, con argomenti per posizione, per nome e con `!`. Non si chiamano `Init`, `Done` e i metodi `local`
(`ipc: conto: method 'x' not found`). Gli attributi non si vedono: serve un metodo; un accessore si chiama con il suo vero nome, `c.get_saldo()`.

**Solo copie.** Argomenti e risultati passano come copie, nel formato di `Save` (sezione 4.2):

- se il metodo modifica un array ricevuto, chi ha chiamato non lo vede. Due argomenti che sono lo stesso oggetto lo restano anche di là;
- non passano funzioni, file, socket, altri `Proxy`, istanze di classi generiche (`versa: cannot serialize ... at argument 1`), né le
  referenze (`versa: a remote method cannot take a reference`);
- un'istanza passa se chi la riceve ha già importato il modulo della sua classe, se no `versa: module geo is not loaded`: un messaggio non
  fa mai caricare un modulo.

**Errori.** Un errore nel metodo arriva a chi ha chiamato, sulla riga della chiamata, con lo stesso messaggio e lo stesso valore di `raise`
(`nil` se il valore non si può salvare); il server continua. Gli errori della comunicazione cominciano con `ipc: `. Senza altro una chiamata aspetta finché
serve; `ipc.Object("conto", timeout := 2000)` mette un limite di due secondi a ogni chiamata: `ipc: conto.Versa: timed out`. Il metodo però può
essere stato eseguito lo stesso: è la risposta che non è arrivata in tempo. Il `Proxy` si può ancora usare.

**Quando si eseguono le chiamate.** Solo durante `ipc.Serve` e mentre il programma aspetta la risposta di una sua chiamata a un `Proxy`; mai fra due
istruzioni qualunque. Per questo due programmi che si chiamano a vicenda non si bloccano. Un metodo che chiama un altro server può però essere richiamato
prima di aver finito: prima di quella chiamata deve lasciare l'oggetto in ordine. Oltre 100 chiamate una dentro l'altra l'errore è
`ipc: too many nested calls`; `ipc.Serve` dentro un metodo che si sta servendo è `Serve: already serving`.

**I gruppi.** `ipc.Servers()` dà i nomi di tutti i server attivi, in ordine alfabetico; `ipc.Servers(group := "calcoli")` solo quelli registrati
con quel gruppo, `ipc.Servers(group := "")` quelli senza. Il gruppo è un'etichetta: il nome resta unico fra tutti i gruppi. Serve
per avviare più volte lo stesso programma, `calcolatore.cpl`:

```
import ipc
class Calcolo
  func int! Primi(int! da, int! a)            -- quanti numeri primi fra da e a
    result := 0
    for int n := da to a
      if all int d := 2 to n - 1 : n mod d <> 0
        result := result + 1
      end
    end
  end
end
var int k := 1
var ipc.Server s := nil
while s = nil                                 -- il primo nome libero: calcolo1, calcolo2...
  s := ipc.Register("calcolo" + Str(k), Calcolo(), group := "calcoli")
  k := k + 1
end
? s.Name
ipc.Serve(3000)
```

e dividere il lavoro fra quelli che ci sono, `chiede.cpl`:

```
import ipc
var array[str] nomi := ipc.Servers(group := "calcoli")
? nomi
var int! totale := 0
var int! da := 2
for each str! nome in nomi                    -- un pezzo a ognuno, uno dopo l'altro
  totale := totale + ipc.Object(nome).Primi(da, da + 999)
  da := da + 1000
end
? "primi fino a ", da - 1, ": ", totale
```

Con due calcolatori avviati, `chiede` stampa:

```
[calcolo1,calcolo2]
primi fino a 2001: 303
```

Qui `chiede` aspetta un calcolatore prima di chiamare il successivo.

**Chi può chiamare.** Solo i programmi dello stesso utente sulla stessa macchina. Il parametro `server` di `Object` e `Servers`, che nel vecchio cpl
nominava un'altra macchina, per ora accetta solo `nil`, `"localhost"` e `"127.0.0.1"`: `Object: only this machine is supported`. L'elenco dei server sta in una cartella
privata dell'utente; la variabile d'ambiente `CPL2_IPC_DIR` ne indica un'altra.

**Quanto costa.** Una chiamata piccola fra due programmi dura circa 70 milionesimi di secondo: conviene per metodi che fanno un lavoro più lungo di così.

Un `Proxy` e un `Server` non si salvano con `Save` e `Clone` non li copia. Un `Proxy` si chiude da solo quando non è più raggiungibile. Per
`verify` una `ipc.Serve` e una chiamata su un `Proxy` possono cambiare qualunque cosa (`docs/verify in cpl2.md` 5.4). Tutte le firme, con gli
esempi, sono in `nativi/ipc.cpl`.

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
corrente. Quindi `./interpreter mod/main` trova `mod/contatore.pcd` e `mod/geo/forme.pcd` da qualunque
cartella lo si lanci.

I moduli nativi (`time`, `file`, `math`, `socket`) vengono prima di un file con lo stesso nome, da ogni cartella.
Un file `geo/math.cpl` si importa da fuori, con `import geo.math`.

**Il nome completo.** Ogni modulo ha un nome solo: il percorso dalla cartella del programma, con i punti.
`geo/base.cpl` è `geo.base` anche per `geo/api.cpl`, che lo importa scrivendo `import base`. Ne segue che:

- un file si esegue **una volta sola** e le sue variabili sono le stesse per tutti, comunque lo si importi;
- due file con lo stesso nome in cartelle diverse sono **due moduli**: se `a/uno` e `b/due` fanno
  `import util`, ognuno riceve l'`util` della sua cartella;
- errori, `e.Module()` e stampe mostrano il nome completo: `geo.base:3: ...`, `<module geo.base>`,
  `<instance of geo.base.punto>`. Solo `import failed: base` riporta il nome scritto nell'`import`.

Il simbolo resta l'ultimo componente: dopo `import base` in `geo/api` si scrive `base.x`.

### 7.2 Compilare

Ogni modulo è compilato a parte (un `.pcd` per ogni `.cpl`):

```sh
./compiler main.cpl geo/forme.cpl contatore.cpl
./interpreter main
```

Con `--jit` l'interprete compila da solo ogni `.cpl` più recente del suo `.pcd`, o senza `.pcd`: il
programma e ogni modulo che un `import` carica da file.

```sh
./interpreter --jit main      # compila main, geo/forme e contatore se servono
```

Un modulo che non compila fa fallire l'import (`jit: compilation of x.cpl failed`, poi `import failed:
x`). `runtest` usa `--jit`, quindi i moduli importati dai test si compilano da soli.

Anche `verify` legge i `.pcd` dei moduli importati, trovati nello stesso modo (ma non li compila:
un `.pcd` vecchio si usa com'è, con una nota su stderr). Con quelli risolve le chiamate `q.f(x)` e
controlla i nomi `q.x` e `from q import x`; un modulo che manca è l'obbligo `import q refuted`
(`docs/verify in cpl2.md`, sezione 5.4).

### 7.3 Moduli e prestazioni

L'accesso qualificato (`forme.lati`) usa una cache in linea nel p-code: la prima volta si cerca il nome,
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

`./interpreter ca` stampa:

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

`./interpreter -i` lavora in un modulo vuoto di nome `stdin`. `./interpreter -i prog` lavora nel modulo
`prog`, dopo averlo eseguito. Gli `import` della sessione si cercano nella cartella del programma (o
nella cartella corrente).

---

## 11. Cosa non c'è ancora

- `from m import x as y`, `from m import *`.
- Numeri casuali (un modulo `random`, non puro).
- Nel modulo `socket`: IPv6, UDP, connessioni cifrate, aspettare più socket insieme, servire più clienti nello stesso momento.
- Nel modulo `ipc`: altre macchine, più chiamate servite nello stesso momento, chiamate che non aspettano la risposta, un `Proxy` come argomento.
- Serializzazione: le istanze di classi generiche, una forma propria di una classe (`ToData`/`FromData`),
  attributi mai salvati (`var default` esclude solo il valore vuoto), il tipo dei contenitori marcati nel file, `file.Save(v, nome)`.
- Nelle func `native` scritte a mano: array, dizionari, date e istanze come parametri, metodi. In `native auto` ci sono.
- Un'interfaccia dichiarata del modulo, da compilare e verificare contro i moduli importati, senza
  rileggerli.
- `verify` fra moduli: le generiche, gli stati, gli invarianti e gli attributi delle classi di altri
  moduli; i moduli letti non si verificano (si verificano a parte, `./verify q`).
- Un percorso di ricerca dei moduli (oggi: solo la cartella del modulo che importa), o un `import` dalla cartella superiore.
- Per un modulo interno, un elenco di chi può importarlo (oggi: la sua cartella e la facciata).
- In una funzione pura la lettura delle variabili di un altro modulo con `q.x` non è controllata.
- Nella sessione interattiva il compilatore non vede i pezzi precedenti: una variabile di blocco con il
  nome di una variabile di un pezzo precedente la nasconde senza errore.
- Costanti: un modo di congelare un valore senza dichiarare una costante (un `Freeze()`), i parametri
  `const`; `verify` controlla il congelamento (obbligo `modifiable`), ma non quello di un contenitore
  dentro un'istanza costante.
