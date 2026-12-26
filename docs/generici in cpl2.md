# I generici in cpl2

Questo manuale descrive i generici come funzionano oggi in cpl2. Gli argomenti sono:

- le classi generiche;
- le func e proc generiche del modulo;
- i metodi generici;
- gli argomenti di tipo scritti esplicitamente;
- l'inferenza degli argomenti di tipo;
- i vincoli;
- i parametri valore (`class [T, int dim] vector`);
- gli errori e le prestazioni.

Ogni esempio è stato eseguito con `./interpreter -c`: gli output riportati sono quelli reali. Negli
output `m` è il nome del modulo, cioè del file senza estensione.

---

## 1. L'idea: template e istanziazione

Una classe, una func, una proc o un metodo possono avere **parametri di tipo**, scritti fra `[` e
`]` subito dopo `class`, `func` o `proc`:

```
class [T] pila ...
func [T] T primo(array[T] a) ...
func [K, V] ... (più parametri, separati da virgole)
```

Un generico da solo è un **template**: non è ancora una classe o una funzione vera, e il suo corpo
non gira alla dichiarazione. Diventa vero quando si danno gli **argomenti di tipo**:

```
pila[int]            -- una classe vera, con T = int
primo[str]           -- una func vera, con T = str
```

Questa operazione si chiama **istanziazione**. Gli argomenti di tipo si possono scrivere
(sezione 5) oppure, per func, proc e metodi, lasciar dedurre dai valori passati (sezione 6).

| | template | istanziazione |
|---|---|---|
| si stampa | `<generic class m.pila[T]>` | `<class m.pila[int]>` |
| si usa come tipo | no | sì |
| si chiama | solo func, proc e metodi, con l'inferenza | sì |

Le istanziazioni sono **in cache**: `pila[int]` scritto due volte è la stessa classe, e `primo[int]`
è sempre la stessa func. Argomenti equivalenti, anche attraverso un alias (`type int intero`, poi
`pila[intero]`), danno la stessa istanziazione.

---

## 2. Classi generiche

```
class [T] pila
  var array[T] elementi := []
  proc metti(T x)
    elementi.Append(x)
  end
  func T togli()
    result := elementi.Remove(elementi.Len - 1)
  end
  func int quanti()
    result := elementi.Len
  end
end
? pila                                 -- <generic class m.pila[T]>
var pila[int] p := pila[int]()
p.metti(1)
p.metti(2)
? p.togli(), " ", p.quanti(), " ", p.T  -- 2 1 int
? pila[int]                            -- <class m.pila[int]>
var pila[str] ps := pila[str]()
ps.metti("a")
? ps.togli()                           -- a
```

- **Il corpo gira con `T` legato.** In `pila[int]` l'attributo `elementi` è un `array[int]` marcato,
  il parametro di `metti` è un `int` e, con `-c`, `p.metti("a")` è un errore di tipo.
- **`T` è un membro costante** dell'istanziazione: `p.T` e `pila[int].T` valgono `int`, `T` compare
  in `Dict` e non si può assegnare.
- **Nei metodi** `T` è sempre quello della classe in cui il metodo è scritto, anche su un'istanza di
  una classe derivata che ha un suo `T` (`docs/classi in cpl2.md`, sezione 7.2).
- **Nessuna varianza:** `pila[int]` e `pila[any]` sono classi diverse e nessuna deriva dall'altra.

### 2.1 Più parametri, ricorsione

```
class [K, V] coppia
  var K chiave
  var V valore
  proc Init(K k, V v)
    chiave := k
    valore := v
  end
end
var coppia[str, int] c := coppia[str, int]("eta", 42)
? c.chiave, " ", c.valore              -- eta 42

class [T] nodo
  var T valore
  var nodo[T] prossimo                 -- una classe generica può usare sé stessa
end
var nodo[int] n := nodo[int]()
n.valore := 1
n.prossimo := nodo[int]()
n.prossimo.valore := 2
? n.valore + n.prossimo.valore         -- 3
```

### 2.2 Ereditarietà

Una classe può derivare da un'istanziazione. Una classe generica può passare i propri parametri alla
base, una classe normale li fissa:

```
class [T] pila_contata(pila[T])
  var int contatore := 0
  proc metti(T x)
    contatore := contatore + 1
    inherited(x)
  end
end
class pila_int(pila[int])
end
var pila_contata[str] q := pila_contata[str]()
q.metti("x")
q.metti("y")
? q.contatore, " ", q.elementi, " ", pila_int().T   -- 2 [x,y] int
```

`pila_int` eredita `T` dalla base come membro, con valore `int`.

---

## 3. Func e proc generiche

Una `func` o una `proc` **del modulo** può avere parametri di tipo. I parametri di tipo valgono nella
firma (parametri e risultato) e nel corpo:

```
func [T] T primo(array[T] a)
  result := a[0]
end
? primo                                -- <generic func m.primo[T]>
? primo[int]([7, 8])                   -- 7
? primo[str]                           -- <func str m.primo[str](array[str] a) -- pcode>
var (str: array[str]) g := primo[str]  -- un'istanziazione è un valore come ogni func
? g(["x", "y"])                        -- x

func [T] array[T] ripeti(T x, int n)
  result := []
  for int i := 1 to n
    result.Append(x)
  end
end
var array[str] r := ripeti[str]("ab", 3)
? r, " ", (r is array[str])            -- [ab,ab,ab] true

proc [T] mostra(T x)
  ? T, ": ", x
end
mostra[float](2)                       -- float: 2.0  (l'int è promosso)

func [T] int conta(array[T] a, T x)
  result := 0
  for each T v in a                    -- T si usa come ogni tipo
    if v = x
      result := result + 1
    end
  end
end
? conta[int]([1, 2, 1], 1)             -- 2
```

- **La firma usa gli argomenti:** in `primo[int]` il parametro è un `array[int]` e il risultato un
  `int`, con la promozione e, con `-c`, il controllo di tipo.
- **`T` nel corpo** vale l'argomento (`var T x`, `(v is T)`, `for each T v`), anche se il modulo ha
  un nome `T`. Non si può assegnare né ridichiarare.
- **Ricorsione:** nel corpo il nome della funzione è la stessa istanziazione, quindi `primo(...)`
  dentro `primo[int]` chiama `primo[int]`.
- **Da un altro modulo:** `import g` e poi `g.id[int](3)`: l'istanziazione vede i nomi del modulo
  che dichiara il template e si stampa con il suo nome (`g.id[int]`).
- **Astratte e leggi:** una generica può essere `abstract`, una func la implementa con `<cmp[int]>`, e può avere leggi:
  `law [T] cmp.opposti(T a, T b) ...` (`docs/leggi in cpl2.md` sezione 3.3). `Compare`, il confronto di `array.Sort`, è una di queste.

---

## 4. Metodi generici

Anche un metodo, in una classe normale o generica, può avere parametri di tipo. Si chiama su
un'istanza; l'istanziazione è legata all'istanza:

```
class scatola
  var any contenuto
  func [U] U come()
    result := contenuto
  end
  func [U] bool e()
    result := (contenuto is U)
  end
end
var scatola s := scatola()
s.contenuto := 5
? s.come[int](), " ", s.e[int](), " ", s.e[str]()   -- 5 true false
? s.come, " ", scatola.come[int]
-- <generic func m.scatola.come[U]> <unbound methf int m.scatola.come[int]() -- pcode>
```

In una classe generica il metodo vede sia `T` della classe sia i suoi parametri:

```
class [T] lista
  var array[T] el := []
  proc metti(T x)
    el.Append(x)
  end
  func [U] array[U] mappa((U: T) f)
    result := []
    for each T x in el
      result.Append(f(x))
    end
  end
end
func float meta(int x)
  result := x / 2.0
end
var lista[int] l := lista[int]()
l.metti(1)
l.metti(2)
? l.mappa[float](meta)                 -- [0.5,1.0]
```

- **`U` è lessicale:** nel corpo vale l'argomento dell'istanziazione, anche se l'istanza ha un campo
  `U`.
- **Ridefinizione:** un metodo generico si ridefinisce con un metodo generico, e la chiamata segue
  la classe dell'istanza come per ogni metodo:

  ```
  class forma
    func [U] str descrivi(U x)
      result := "forma " + x
    end
  end
  class cerchio(forma)
    func [U] str descrivi(U x)
      result := "cerchio, " + inherited(x)
    end
  end
  var forma f := cerchio()
  ? f.descrivi[str]("rossa")           -- cerchio, forma rossa
  ```

  Ridefinirlo con un metodo normale, o il contrario, è un errore alla fine della classe: `class
  m.B: f is generic in m.A but not in m.B`.
- **`inherited(x)`** in un metodo generico chiama la versione della base con **gli stessi argomenti
  di tipo**. `inherited.m[str](x)` e la chiamata qualificata `A.m[str](x)` danno il metodo della base
  legato all'istanza.
- **Ricorsione:** `m[U](x)` nel corpo chiama il metodo dell'istanza, quindi la versione ridefinita in
  una derivata.
- **Metodi speciali:** `Init`, `Slice`, `Storeslice`, `Multislice`, `Multistoreslice`, `Eq`, `Clone`, `Print`, `Done`, `Call`
  e gli accessori `get_x`/`set_x` non possono essere generici (`class m.C: Init cannot be generic`).

---

## 5. Argomenti di tipo espliciti

Gli argomenti si scrivono fra `[` e `]` dopo il nome, ovunque serva un tipo e nelle espressioni:

| scrittura | dove |
|---|---|
| `var pila[int] p`, `proc f(pila[str] q)`, `array[pila[int]]` | come tipo |
| `class C(pila[int])`, `class C <pila[int]>` | come base o conformità |
| `pila[int]()`, `coppia[str, int]("a", 1)` | creare un'istanza |
| `primo[int]`, `primo[int]([7])`, `s.come[int]()` | istanziare o chiamare una func o un metodo |

Un argomento può essere ogni tipo: un tipo di base, una classe (`pila[punto]`), un'altra
istanziazione (`pila[pila[int]]`), `array[...]`, `dict[...]`, `tuple[...]`. Un'**unione**, un `T!`,
un tipo `with` o una firma, in un'espressione, si passano attraverso un alias `type`:

```
type pila[int|str] mista
var mista m := mista()
m.metti(1)
m.metti("a")
? m.elementi                           -- [1,a]
```

In un'espressione `g[a, b]` è la stessa sintassi dell'indicizzazione con più indici (`m[i, j]`,
`docs/tipi in cpl2.md` sezione 5): un nome può essere un tipo o una variabile, quindi decide il
valore a runtime. Un generico (classe, func, metodo) si istanzia, ogni altro valore si indicizza. Gli
argomenti sono espressioni o tipi che iniziano con una parola riservata (`int`, `array[str]`...); nei
tipi (`var coppia[str, int] c`) la sintassi è quella dei tipi.

Decide il **valore**, non il nome: una variabile che contiene un template si istanzia come il
template, e la stessa riga indicizza se la variabile contiene un array.

```
class [T, int dim] vector
  var int n := dim
end
var any g := vector
? g[int, 10]().n                       -- 10: g vale il template, si istanzia
g := [[1, 2], [3, 4]]
? g[1, 0]                              -- 3: g vale un array, si indicizza
```

O si scrivono **tutti** gli argomenti di tipo, o nessuno (e allora si inferiscono, sezione 6).

---

## 6. Inferenza degli argomenti di tipo

Una func, una proc o un metodo generico chiamato **senza** argomenti di tipo li deduce dai valori
degli argomenti, a runtime. Poi la chiamata è esattamente quella con gli argomenti scritti: stessa
istanziazione in cache, stessi vincoli, stessa promozione, stesso controllo di tipo con `-c`.

```
func [T] T primo(array[T] a)
  result := a[0]
end
? primo([7, 8]), " ", primo(["a", "b"])        -- 7 a
? primo[int]                                   -- <func int m.primo[int](array[int] a) -- pcode>

func [T] T max(T a, T b)
  if a > b
    result := a
  else
    result := b
  end
end
? max(3, 9), " ", max("pera", "mela"), " ", max(1, 2.5)   -- 9 pera 2.5
```

La seconda riga mostra che `primo([7, 8])` ha creato la stessa `primo[int]` che si ottiene
scrivendola.

### 6.1 Il tipo dato da un valore

Un argomento passato a un parametro scritto `T` dà a `T` **il tipo del valore**:

```
proc [T] tipo(T x)
  ? T
end
tipo(5)                                -- int
tipo("s")                              -- str
tipo([1, 2])                           -- array[any]
tipo(|1, "a"|)                         -- tuple[int,str]
```

| valore | tipo dato |
|---|---|
| `5`, `"s"`, `2.5`, `true`, una data | il suo tipo di base |
| un'istanza | la sua classe (non le basi) |
| un valore di enum | l'enum |
| un array o dict **marcato** (`var array[float] a`) | il suo tipo (`array[float]`) |
| un array o dict **aperto** (`[1, 2]`, `{"a": 1}`) | `array[any]`, `dict[any]` |
| una tupla | la tupla dei tipi dei suoi elementi |
| `nil` | **nessuna informazione** |

### 6.2 Dentro la struttura del parametro

Quando `T` sta dentro il tipo del parametro, l'inferenza scende nella struttura:

```
var array[float] af := [1.5]
proc [T] elementi(array[T] a)
  ? T
end
elementi([1, 2])                       -- int         (dagli elementi dell'array aperto)
elementi(af)                           -- float       (dal tipo dell'array marcato)
elementi([[1], [2]])                   -- array[any]  (gli elementi sono array aperti)

class [T] pila
end
class pila_testi(pila[str])
end
proc [T] contenuto(pila[T] p)
  ? T
end
contenuto(pila[int]())                 -- int
contenuto(pila_testi())                -- str  (anche da una classe derivata)

proc [K, V] coppia(dict[K] d, tuple[K, V] t)
  ? K, " ", V
end
coppia({"a": 1}, |2, "x"|)             -- int str
```

| tipo del parametro | da dove viene `T` |
|---|---|
| `T` | il tipo del valore (6.1) |
| `T!` | come `T` |
| `array[T]`, `dict[T]` | dal tipo di un contenitore marcato; da ogni elemento (valore, per un dict) di uno aperto |
| `tuple[T, U]` | da una tupla della stessa lunghezza, posizione per posizione |
| `generator[T]` | dal tipo degli elementi del generatore, senza eseguirlo |
| `pila[T]` (classe generica) | da un'istanza di `pila[x]`, di una classe che ne deriva o di una classe conforme (`<pila[x]>`) |
| `T valori ...`, `T d*` (variadici) | da ogni valore raccolto |
| `T@ x` con `@v` | dal tipo **dichiarato** della variabile `v` |
| unioni, firme, tipi `with` | nessuna informazione |

Altri esempi: variadici, riferimenti e parametri per nome.

```
func [T] int quanti(T valori ...)
  result := valori.Len
end
? quanti(1, 2, 3)                      -- 3

proc [T] azzera(T@ x)
  ? T
  x := nil
end
var int k := 3
azzera(@k)                             -- int

proc [T] p(T x, int volte := 1)
  ? x, " ", volte
end
p(volte := 2, x := "ciao")             -- ciao 2
```

Gli elementi `nil` non danno informazione, ma non la impediscono:

```
var any v := primo([nil, 3])           -- T = int, dal 3
? v                                    -- nil
```

### 6.3 I conflitti

Se più argomenti danno informazione sullo stesso parametro, i tipi devono **coincidere**. L'unica
eccezione è `int` con `float`, che dà `float`, come la promozione: `max(1, 2.5)` è `max[float]`.

Ogni altro conflitto è un errore; l'inferenza non sceglie unioni né antenati comuni:

```
? max(1, "a")      -- cannot infer T of func m.max: int and str
? primo([1, "a"])  -- cannot infer T of func m.primo: int and str
```

Due classi diverse sono un conflitto anche se una deriva dall'altra: con `class B(A)`, `max(A(),
B())` dà `cannot infer T of func m.max: m.A and m.B`. In quel caso si scrive l'argomento:
`max[A](A(), B())`.

### 6.4 Quando non si può inferire

Un parametro di tipo su cui nessun argomento dà informazione è un errore:

```
func [T] T crea()
end
? crea()           -- cannot infer T of func m.crea: give its type arguments
? primo([])        -- cannot infer T of func m.primo: give its type arguments
? max(nil, nil)    -- cannot infer T of func m.max: give its type arguments
```

Succede quando `T` compare solo nel risultato, quando gli argomenti sono `nil` o contenitori vuoti,
quando il parametro non è passato e quando `T` sta solo dentro un'unione, una firma o un `with`. La
soluzione è sempre la stessa: scrivere gli argomenti (`crea[int]()`).

### 6.5 Metodi e `inherited`

Anche i metodi generici inferiscono: su un'istanza, nel corpo (ricorsione), con `inherited.m(x)` e
con la chiamata qualificata `A.m(x)`.

```
class C
  func [U] int conta(array[U] a, int i)
    if i >= a.Len
      result := 0
    else
      result := 1 + conta(a, i + 1)    -- U inferito di nuovo a ogni chiamata
    end
  end
  func [U] U identita(U x)
    result := x
  end
end
? C().conta([1, 2, 3], 0), " ", C().identita("x")   -- 3 x

class A
  func [U] str m(U x)
    result := "A " + x
  end
end
class B(A)
  func [U] str m(U x)
    result := "B " + inherited(x)      -- gli stessi argomenti di tipo di questa chiamata
  end
  func str n()
    result := inherited.m("y") + ", " + A.m("w")    -- inferiti
  end
end
? B().m("z"), " | ", B().n()           -- B A z | A y, A w
```

In un metodo generico istanziato `inherited(x)` **non** inferisce: riusa gli argomenti di tipo della
chiamata in corso.

### 6.6 Cosa non inferisce

- **Il costruttore di una classe generica:** `pila()` resta l'errore `class m.pila is generic: give
  its type arguments`. Si scrive `pila[int]()`.
- **Il tipo atteso del risultato:** in `var int x := crea()` il `var int` non dice niente a `crea`.
- **Un uso come tipo:** `(1 is primo)` è `func m.primo is generic: give its type arguments`.

### 6.7 L'inferenza dipende dai valori

L'inferenza guarda il valore che arriva, non il tipo dichiarato della variabile (salvo `@v`). Con
`var any x`, `id(x)` istanzia `id[int]` se `x` vale `5` e `id[str]` se vale `"a"`. In un programma
che passa valori di tipi diversi nascono più istanziazioni, tutte in cache.

---

## 7. Vincoli

Un parametro di tipo può avere un **vincolo**, scritto con `<`: l'argomento deve stare nel tipo del
vincolo, per esempio essere una sua classe derivata. Vale per classi, func, proc e metodi, con gli
argomenti scritti e con quelli inferiti:

```
class ordinabile
  func int confronta(any altro)
    result := 0
  end
end
class numero(ordinabile)
  var int v
  proc Init(int x)
    v := x
  end
  func int confronta(any altro)
    result := v - altro.v
  end
end
func [T<ordinabile>] T massimo(array[T] a)
  result := a[0]
  for each T x in a
    if x.confronta(result) > 0
      result := x
    end
  end
end
? massimo[numero]([numero(3), numero(7), numero(5)]).v     -- 7
class [T<ordinabile>] ordinata
end
var ordinata[numero] o := ordinata[numero]()
? o.T                                  -- <class m.numero>
```

Un argomento che non rispetta il vincolo è un errore all'istanziazione:

```
? massimo[int]([1])   -- func m.massimo: int does not satisfy the constraint m.ordinabile of T
```

Con l'inferenza vale lo stesso. `massimo([numero(3)])` funziona perché la classe dedotta è
`numero`; `massimo([1])` dà lo stesso errore di `massimo[int]`.

Un parametro può avere più vincoli, `[T<a, b>]`: l'argomento deve rispettarli **tutti**. Un vincolo
è un nome: una classe, un'istanziazione (`[T<pila[int]>]`), un alias. Per un tipo di base o
un'unione si passa da un alias (`type float reale`, poi `[T<reale>]`).

### 7.1 Quali argomenti rispettano un vincolo

All'istanziazione ogni argomento di tipo si confronta con ogni vincolo del suo parametro: l'argomento
deve essere un **sottotipo** del vincolo, con la stessa relazione che decide se una firma o un
contenitore marcato entra in un altro (`docs/tipi in cpl2.md`). Non si guarda nessun valore: si
confrontano due tipi.

```
class ordinabile
end
class numero(ordinabile)
end
class intero(numero)
end
class conforme <ordinabile>
end
class altro
end
class [T<ordinabile>] ord
end
? ord[numero].T, " ", ord[intero].T, " ", ord[conforme].T, " ", ord[ordinabile].T
-- <class m.numero> <class m.intero> <class m.conforme> <class m.ordinabile>
? ord[altro]   -- class m.ord: m.altro does not satisfy the constraint m.ordinabile of T
? ord[any]     -- class m.ord: any does not satisfy the constraint m.ordinabile of T
```

| argomento | rispetta il vincolo `V` quando |
|---|---|
| una classe | è `V`, ne deriva (anche indirettamente) o dichiara conformità a `V` (`<V>`), anche attraverso una base |
| un tipo di base | è lo stesso tipo: `int` **non** rispetta un vincolo `float` (la promozione vale per i valori, non per i tipi) |
| `any` | solo se il vincolo è `any` |
| un'unione `A\|B` | **ogni** alternativa rispetta `V` |
| qualunque, con un vincolo unione `A\|B` | rispetta **almeno una** alternativa |
| qualunque, con un vincolo `V!` | esclude `nil` e rispetta `V`: `int!` rispetta `int!`, `int` no |
| `T!` | `T` rispetta `V` |
| un tipo `with` | il suo tipo base rispetta `V` (il predicato non conta) |
| `array[E]`, `dict[E]` | il vincolo è dello stesso genere e `E` rispetta il suo elemento: `array[numero]` rispetta `array[ordinabile]`, `array[any]` no |
| `tuple[...]` | stessa lunghezza, posizione per posizione |
| un'istanziazione | come ogni classe: con il vincolo `pila[int]` vanno bene `pila[int]` e le classi che ne derivano (`class pila_int(pila[int])`), `pila[any]` no (nessuna varianza) |
| una firma | entra nella firma del vincolo con le regole delle firme (parametri controvarianti, risultato covariante) |

Gli argomenti che non sono classi si passano attraverso un alias, come i vincoli:

```
type float reale
proc [T<reale>] pr()
  ? T
end
pr[float]()                            -- float
pr[int]()      -- proc m.pr: int does not satisfy the constraint float of T

type int|str testo_o_numero
proc [T<testo_o_numero>] pu()
  ? T
end
pu[int]()                              -- int
pu[testo_o_numero]()                   -- int|str
type int|str|float tre
pu[tre]()      -- proc m.pu: int|str|float does not satisfy the constraint int|str of T
type numero|altro na
? ord[na]      -- class m.ord: m.numero|m.altro does not satisfy the constraint m.ordinabile of T

type int! obbligatorio
proc [T<obbligatorio>] pb()
  ? T
end
pb[obbligatorio]()                     -- int!
pb[int]()      -- proc m.pb: int does not satisfy the constraint int! of T
```

Con più vincoli l'argomento deve rispettarli tutti, quindi di solito è una classe che deriva da
ognuno:

```
proc [T<ordinabile, altro>] due()
end
class entrambi(numero, altro)
end
due[entrambi]()                        -- va bene
due[numero]()  -- proc m.due: m.numero does not satisfy the constraint m.altro of T
```

Alcune conseguenze:

- **Il controllo si fa a ogni istanziazione**, prima di cercare nella cache: anche `ord[numero]`
  scritto per la seconda volta ricontrolla il vincolo (è un confronto fra tipi, non esegue codice).
- **Argomenti equivalenti danno la stessa istanziazione.** Con `type numero|intero ni`, `ord[ni]` è
  `ord[numero]`: `intero` deriva da `numero`, quindi i due tipi sono sottotipi l'uno dell'altro e la
  cache restituisce la classe già creata (`ord[ni].T` stampa `<class m.numero>`).
- **Con l'inferenza** il vincolo si controlla sul tipo dedotto (6.1): `id(intero())` con `func
  [T<ordinabile>] T id(T x)` istanzia `id[m.intero]`, `id(5)` dà `func m.id: int does not satisfy the
  constraint m.ordinabile of T`. Poiché un'istanza dà la sua classe e non le basi, il vincolo è
  rispettato da ogni istanza di una classe che deriva da quella del vincolo.
- **Il vincolo non è un'interfaccia controllata nel corpo.** Il corpo gira con le regole di sempre:
  un metodo che il vincolo non ha si può chiamare, e fallisce solo a runtime su un argomento che non
  lo ha.

  ```
  class numero(ordinabile)
    func int extra()
      result := 42
    end
  end
  func [T<ordinabile>] int usa(T x)
    result := x.extra()
  end
  ? usa(numero())                      -- 42
  ? usa(ordinabile())   -- name 'extra' not found in istance of class m.ordinabile
  ```

### 7.2 Controlli alla dichiarazione

I vincoli si valutano quando il template viene dichiarato, e lì si controlla che possano essere
soddisfatti. Sono errori alla dichiarazione, anche come alternativa di un'unione o dentro un `T!`:

| vincolo | messaggio |
|---|---|
| un template senza argomenti (`[T<pila>]`) | `class m.pila is generic: give its type arguments` |
| un valore che non è un tipo (`[T<k>]`, `k` = 3) | `proc m.f: 3 is not a type` |
| un tipo `with` | `proc m.f: a with type cannot be a constraint` |

Un tipo `with` controlla dei valori, non dei tipi: fra tipi è uguale solo a sé stesso, quindi
nessun argomento lo rispetterebbe. Poiché i vincoli si valutano alla dichiarazione, la classe del
vincolo deve essere già dichiarata.

### 7.3 Vincoli e ridefinizioni

Un metodo generico che ridefinisce quello di una base deve avere lo **stesso numero di parametri di
tipo**, e per ogni parametro può **allargare** il vincolo, non restringerlo: chi usa un riferimento
della base deve poter passare tutti gli argomenti che la base accetta.

```
class s
end
class s2(s)
end
class A
  proc [U<s2>] p()
    ? "A"
  end
end
class B(A)
  proc [U<s>] p()                      -- più largo: va bene
    ? "B"
  end
end
var A x := B()
x.p[s2]()                              -- B
```

Ogni vincolo della ridefinizione deve essere un supertipo di un vincolo della base; togliere un
vincolo va sempre bene, aggiungerlo no. Il controllo si fa alla fine della classe, rispetto a ogni
base diretta:

```
class C(A)
  proc [U<s2>] p()  -- va bene: uguale
  end
end
class D(B)
  proc [U<s2>] p()  -- class m.D: the constraint m.s2 of U in p is narrower than in m.B
  end
end
```

Il prezzo dell'allargare: se la ridefinizione chiama `inherited()` con un argomento che la base non
accetta (qui `B().p[s]()` con un `inherited()` nel corpo di `B.p`), l'errore è quello del vincolo
della base, a runtime: `proc m.A.p: m.s does not satisfy the constraint m.s2 of U`. La ridefinizione che allarga deve gestire da sé i tipi in più.

---

## 8. Parametri valore

Fra i parametri di un generico possono esserci anche **valori**: un tipo seguito da un nome
(change parametri-valore). Il valore fa parte dell'istanziazione: `vector[int, 3]` e
`vector[int, 4]` sono classi diverse, e tutte le istanze di `vector[int, 3]` vedono `dim` uguale a 3.

```
class [T, int dim] vector
  var array[T] a local
  proc Init()
    a := []
    for int i := 0 to dim-1
      a.Append(nil)
    end
  end
  func int Quanti()
    result := dim
  end
end
var vector[int, 3] v := vector[int, 3]()
? v.Quanti()                           -- 3
? vector[int, 3].dim                   -- 3
? vector[int, 3]                       -- <class m.vector[int, 3]>
? vector                               -- <generic class m.vector[T, int dim]>
? (v is vector[int, 4])                -- false
const int n := 3
? (v is vector[int, n])                -- true
```

- **Argomenti.** In un tipo un nome (variabile, costante, parametro) o un letterale: intero, anche
  negativo, stringa, `true`, `false`, data `#...#`; un'espressione calcolata (`var vector[int, n+1]
  v`) no: si passa da una `const`. In un'espressione invece ogni espressione va bene:
  `vector[int, n+1]()`, `(v is vector[int, n * 2])`. Due istanziazioni con valori uguali (stesso tipo e `=`) sono la stessa classe.
- **Nel corpo** il parametro è una costante, come `T`: nei metodi è quello della classe in cui sono
  scritti, nella classe istanziata è un membro (`vector[int, 3].dim`, `v.dim`, in `Dict`).
  Assegnarlo è `'dim' is a constant and cannot be assigned`, ridichiararlo `'n' is a value
  parameter and cannot be declared`.
- **Func e proc**, anche metodi: `func [int n] int doppio()` e `doppio[21]()` dà `42`.
- **Tipi ammessi:** `int`, `str`, `bool`, `date`, `datetime`, `clocktime`, enum, i loro `T!`, le
  unioni di questi e i tipi `with` su questi; non `float` (l'uguaglianza esatta renderebbe fragile
  la cache), i contenitori (modificabili), le classi, `any`. Si controlla alla dichiarazione:
  `class m.v: float cannot be the type of a value parameter`.

```
enum colore rosso, verde
class [colore c, str s] etichetta
end
? etichetta[colore.rosso, "a"]         -- <class m.etichetta[colore.rosso, "a"]>
type int with this>0 positivo
class [positivo k] pos
end
? pos[2]                               -- <class m.pos[2]>
```

- **Il valore si controlla** all'istanziazione con le regole di `is`: niente `nil`, nessuna
  promozione, e il predicato di un `with` gira sempre, anche senza `-c` (`pos[0]` è `class m.pos: 0
  is not a valid value for int with(...) k`).
- **Inferenza e uniformità.** Chiamata senza argomenti, una generica deduce un parametro valore dalle
  istanze di una classe istanziata scritta nel tipo dei parametri, e i valori dati da più argomenti
  devono essere uguali, sempre (anche senza `-c`):

```
proc [T, int n] somma(vector[T,n] a, vector[T,n] b)
  ? "stessa dimensione: ", n
end
somma(v, vector[int, 3]())             -- stessa dimensione: 3
somma(v, vector[int, 4]())             -- cannot infer n of proc m.somma: 3 and 4
```

  Con gli argomenti scritti (`somma[int, 3](v, w)`) il controllo è quello dei tipi dei parametri,
  quindi solo con `-c`. Per i valori non c'è l'allargamento `int`/`float` dei tipi.
- **Una sola istanziazione per gerarchia.** Una classe non può avere fra le basi e le conformità
  (anche indirette) due istanziazioni diverse dello stesso template: `class D(vector[int,10],
  vector[int,20])` è l'errore, alla fine della classe, `class m.D inherits two instantiations of the
  generic class m.vector: m.vector[int, 10] and m.vector[int, 20]`. La stessa istanziazione raggiunta
  per due strade va bene. Vale per ogni classe generica, non solo con i parametri valore: altrimenti
  `dim` nei metodi sarebbe ambiguo e l'inferenza potrebbe dedurre dalla base sbagliata.
- **Ridefinizione di un metodo generico:** in ogni posizione lo stesso genere di parametro, e per un
  parametro valore lo stesso tipo (`class m.B: p has a value parameter n in m.A but not in m.B`,
  `class m.B: the value parameter n of p is int in m.A but str in m.B`).

---

## 9. Errori

Errori a runtime (con `m` il modulo):

| situazione | messaggio |
|---|---|
| template usato come classe, tipo o costruttore | `class m.pila is generic: give its type arguments` |
| numero sbagliato di argomenti | `class m.pila takes 1 type arguments, got 2` |
| argomento che non è un tipo (`primo[k]`, `k` = 5) | `func m.primo: 5 is not a type` |
| argomenti a qualcosa che non è generico | `class m.C is not generic`, `func m.f is not generic` |
| vincolo non rispettato | `func m.vinc: int does not satisfy the constraint m.ord of T` |
| vincolo che è un template | `class m.pila is generic: give its type arguments` |
| vincolo che non è un tipo | `proc m.f: 3 is not a type` |
| vincolo `with` | `proc m.f: a with type cannot be a constraint` |
| ridefinizione con un vincolo più stretto | `class m.B: the constraint m.s2 of U in p is narrower than in m.A` |
| ridefinizione con un altro numero di parametri | `class m.B: p takes 1 type parameters in m.A but 2 in m.B` |
| conflitto nell'inferenza | `cannot infer T of func m.max: int and str` |
| nessuna informazione per l'inferenza | `cannot infer T of func m.crea: give its type arguments` |
| metodo generico ridefinito come normale (o il contrario) | `class m.B: f is generic in m.A but not in m.B` |
| metodo speciale generico | `class m.C: Init cannot be generic` |
| tipo non ammesso per un parametro valore | `class m.v: float cannot be the type of a value parameter` |
| valore non valido per un parametro valore | `class m.vector: "dieci" is not a valid value for int dim` |
| valori dedotti diversi | `cannot infer n of proc m.somma: 3 and 4` |
| due istanziazioni dello stesso template in una gerarchia | `class m.D inherits two instantiations of the generic class m.vector: m.vector[int, 10] and m.vector[int, 20]` |
| ridefinizione con un altro genere di parametro | `class m.B: p has a value parameter n in m.A but not in m.B` |
| ridefinizione con un altro tipo del valore | `class m.B: the value parameter n of p is int in m.A but str in m.B` |

Per un metodo il nome è qualificato dalla classe: `cannot infer U of func m.C.m: give its type
arguments`.

Errori di compilazione:

| sorgente | messaggio |
|---|---|
| `T := 1` in un generico | `'T' is a constant and cannot be assigned` |
| `var int T` o un parametro chiamato `T` | `'T' is a type parameter and cannot be declared` |
| `var int n` con `n` parametro valore | `'n' is a value parameter and cannot be declared` |

---

## 10. Prestazioni

- **Una chiamata normale non paga niente** per i generici.
- **Ogni `primo[int]` scritto in un'espressione** cerca l'istanziazione nella cache, e ogni chiamata
  inferita in più deduce gli argomenti: circa il doppio di una chiamata con gli argomenti scritti.
- In un ciclo stretto conviene istanziare una volta e chiamare la variabile:

```
func [T] T id(T x)
  result := x
end
var any g := id[int]                   -- una sola istanziazione
var int s := 0
for int i := 1 to 3
  s := s + g(i)
end
? s                                    -- 6
```

---

## 11. Cosa non c'è ancora

- **Inferenza** per il costruttore delle classi generiche e dal tipo atteso del risultato;
  argomenti di tipo scritti in parte; unioni o antenati comuni in un conflitto (`max(A(), B())`);
  una cache per punto di chiamata.
- **Varianza:** `pila[int]` non è un `pila[any]`.
- **Vincoli che nominano i parametri** (`[T, U<pila[T]>]`).
- **Unioni, `T!`, `with` e firme scritti direttamente** come argomenti in un'espressione: si passa
  da un alias `type`.
- **Generici nelle interfacce:** `<I>` non controlla le firme dei metodi, generici o no.
- **Parametri valore:** espressioni calcolate negli argomenti (`vector[T, n+m]`), la forma implicita
  (`n` usato senza dichiararlo in `[int n]`), l'inferenza nel costruttore (`vector(1, 2, 3)`), un
  attributo costante fissato da `Init` (il valore per oggetto invece che per tipo).
- **Metodi speciali generici:** `Init`, `Slice`, `Storeslice`, `Multislice`, `Multistoreslice`, `Eq`, `Clone`, `Print`, `Done`, `Call` e gli accessori.
- **`verify`:** controlla i vincoli delle istanziazioni delle generiche del modulo, scritte e
  inferite (`constraint T of f`, `type arguments of f`), e risolve le chiamate quando i vincoli valgono
  certamente e, per l'inferenza, i tipi dedotti sono esatti; le generiche con parametri valore e i
  metodi generici restano opachi. Un metodo generico è verificato con il parametro di tipo
  sconosciuto. Dei parametri valore conosce solo quelli `int`/`bool` delle classi, nei loro metodi, e
  i valori delle istanziazioni scritte con letterali (obblighi `type of x` e `infer n of p`).

Altri dettagli: `docs/classi in cpl2.md` (sezione 7) e `docs/tipi in cpl2.md` (sezione 6.1).
