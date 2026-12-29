# Le classi in cpl2

Questo manuale descrive le classi come funzionano oggi in cpl2. Gli argomenti sono:

- dichiarare una classe e creare le istanze;
- la derivazione e la ridefinizione dei metodi;
- la chiamata della versione della base (`inherited` e la chiamata qualificata);
- l'ereditarietà multipla e il "diamante";
- la conformità a un'interfaccia (`<I>`);
- le classi generiche e i metodi generici;
- i modificatori dei membri: `abstract`, `const`, `local`, `pure`;
- gli stati di una classe (`with` nel corpo).

Ogni esempio è stato eseguito con `./cpl2 -c`: gli output riportati sono quelli reali.

---

## 1. Dichiarare una classe

Una classe contiene **attributi** (`var`) e **metodi** (`proc` e `func`):

```
class Punto
  var float x := 0.0
  var float y := 0.0
  proc Init(float x, float y)
    this.x := x
    this.y := y
  end
  func float norma2()
    result := x * x + y * y
  end
  proc sposta(float dx, float dy)
    x := x + dx
    y := y + dy
  end
end

var Punto p := Punto(3, 4)
? p.norma2()            -- 25.0
p.sposta(1, 1)
? p.x, " ", p.y         -- 4.0 5.0
? p                     -- <instance of e1.Punto>
? (p is Punto)          -- true
```

### 1.1 Istanze e costruttore `Init`

- `Punto(args)` crea un'istanza e chiama il suo `Init` con gli argomenti. Il valore dell'espressione
  è l'istanza.
- `Init` deve essere una `proc`, altrimenti `class m.Punto: Init must be a proc`.
- Gli argomenti seguono le regole di ogni chiamata: posizionali, per nome (`Punto(y := 1, x := 2)`),
  con default, `x!`. Un parametro non passato vale il suo default, o `nil`.
- Senza `Init`, `Punto()` crea l'istanza; `Punto(1)` è un errore: `without Init the constructor takes
  no parameters`.
- L'`Init` della base **non** viene chiamato da solo: una derivata con il suo `Init` lo chiama con
  `inherited(...)` (sezione 3). Una derivata senza `Init` eredita quello della base come ogni altro
  metodo.

### 1.2 Attributi e inizializzatori

`var T x := e` in una classe è un **inizializzatore**: l'espressione si calcola **per ogni istanza**,
alla creazione, **prima** di `Init`, nell'ordine del testo.

- Un inizializzatore vede gli attributi precedenti (quelli successivi valgono ancora `nil`), i metodi,
  `this` e i nomi del modulo. Non vede i parametri di `Init`.
- Un errore in un inizializzatore ferma la costruzione: `Init` non parte.
- Nella gerarchia gli inizializzatori girano **dalle basi alla derivata**, e ogni classe **una sola
  volta**, anche nel diamante (sezione 5).
- Letto dalla classe (`Punto.x`), un attributo vale `nil`: il valore esiste solo nelle istanze.

```
class Contatore
  var int n := 0
  var int doppio := n * 2     -- vede n, gia' inizializzato
end
? Contatore().doppio          -- 0
```

**Un attributo `T!` deve avere un valore alla fine della costruzione**: dall'inizializzatore, o da `Init` (anche quello della base,
chiamato con `inherited`). Con `-c` si controlla dopo `Init` e prima degli invarianti, sulla riga della costruzione:

```
class Conto
  var str! nome
  var int! saldo
  proc Init(str! n)
    nome := n
  end
end
var Conto c := Conto("Ada")    -- con -c: m:8: Conto: attribute saldo has no value
```

Dentro `Init` leggere un `T!` non ancora assegnato è `saldo: used before being assigned`. Fanno eccezione gli attributi dentro un
`with` di classe (sezione 9), che nascono `nil`: se ne controlla solo la lettura.

`var default T x, y` inizializza ogni attributo col valore vuoto del tipo (`0`, `""`, `[]`, ...: `docs/tipi in cpl2.md`, sezione 3.1),
con un contenitore nuovo per ogni istanza. In più `Save` **non scrive** l'attributo finché ha quel valore. Il tipo si controlla
alla dichiarazione della classe (in una classe generica, all'istanziazione), e non si può usare dentro un `with` di classe.

```
class Scheda
  var default int visite
  var default array[str] note
end
var Scheda a := Scheda(), b := Scheda()
a.note.Append("x")
? a.visite, " ", a.note, " ", b.note      -- 0 [x] []
```

### 1.3 Nomi dentro un metodo

Un nome semplice in un metodo si cerca in quest'ordine:

1. i parametri e le variabili locali del metodo;
2. gli attributi e i metodi dell'istanza (anche ereditati);
3. i nomi del modulo in cui il metodo è scritto.

Quindi `x := x + dx` in `sposta` scrive l'attributo. `this.x` è la stessa cosa scritta per esteso, e
serve quando un parametro ha lo stesso nome (`this.x := x` in `Init`). Per raggiungere un nome del
modulo nascosto da un attributo si usa `thismodule.nome`.

- `this` è l'istanza nei metodi, negli inizializzatori degli attributi (`var any me := this`) e nelle
  condizioni degli stati (sezione 9). Fuori dalle classi vale come `thismodule`.
- Un metodo chiamato per nome da un altro metodo è quello della **classe dell'istanza**: il dispatch è
  dinamico (sezione 2.2).

### 1.4 Nomi bloccati

Una classe "blocca" i nomi del modulo che i suoi metodi usano: nessuna classe della gerarchia può avere
un membro con quel nome. Senza questa regola un metodo della base finirebbe a leggere l'attributo
della derivata invece della variabile del modulo.

```
var int contatore := 0
class A
  proc p()
    contatore := contatore + 1      -- usa il nome del modulo
  end
end
class B(A)
  var int contatore                  -- errore
end
-- class m.B: name 'contatore' is blocked by class m.A (module name used in its methods)
```

### 1.5 Metodi speciali e accessori

- **Indicizzazione:**
  - `c[i]` su un'istanza chiama `c.Slice(i)`, che deve essere una `func` con un solo parametro;
  - `c[i] := v` chiama `c.Storeslice(i, v)`, che deve essere una `proc` con due parametri;
  - con più indici, `c[i, j]` chiama `c.Multislice(i, j)`, che deve essere una `func`, e `c[i, j] :=
    v` chiama `c.Multistoreslice(v, i, j)`, una `proc` con almeno due parametri: il **valore per
    primo**, così gli indici possono essere variadici. Numero e tipi degli indici seguono le regole
    delle chiamate (`too many parameters calling Multislice`). Senza il metodo: `class m.C: Multislice
    not defined` (`Multistoreslice not defined`).

```
class Matrice
  var array[float] v := [0.0, 0.0, 0.0, 0.0]
  func float Multislice(int i, int j)
    result := v[i * 2 + j]
  end
  proc Multistoreslice(float x, int i, int j)
    v[i * 2 + j] := x
  end
end
var Matrice m := Matrice()
m[1, 0] := 2
? m[1, 0], " ", m.v                   -- 2.0 [0.0,0.0,2.0,0.0]
```
- **Uguaglianza:** `a = b` con `a` istanza chiama `a.Eq(b)`, e `a <> b` vale `not a.Eq(b)`.
  - `Eq` deve essere una `func` con un solo parametro (`class m.C: Eq must be a func with one
    parameter`), non generica; si eredita e si ridefinisce come gli altri metodi. Non deve essere
    `pure`, ma conviene: è chiamato anche in `pre`, `post` e nelle leggi senza controllo di purezza.
  - Il risultato deve essere un bool: `Eq: the result is not a bool: 1`.
  - **Senza `Eq`** vale l'identità: `a = b` è vero solo se `b` è la stessa istanza, per ogni `b`, e
    non è mai un errore.
  - Decide l'operando sinistro: `1 = p` resta `int op = with a non int`. Con `nil` (a destra o a
    sinistra) `Eq` non è chiamato e il risultato è `false`.

```
class Punto
  var int x
  func bool Eq(Punto o)
    result := x = o.x
  end
end
class Senza
end
var Punto a := Punto()
var Punto b := Punto()
a.x := 1
b.x := 1
var Senza s1 := Senza()
var Senza s2 := Senza()
? a = b, " ", a <> b                -- true false
? s1 = s1, " ", s1 = s2, " ", s1 = 1  -- true false false
```

- **Copia:** `o.Clone()` dà una **copia profonda** dell'istanza, indipendente dall'originale.
  - **Senza `Clone`** nella classe è la copia di default: una nuova istanza della stessa classe con gli
    attributi copiati in profondità (gli array, i dict, le tuple e le istanze che contengono sono
    copiati a loro volta, gli altri valori condivisi). **Non** si eseguono `Init` né gli
    inizializzatori; gli invarianti della classe si controllano sulla copia (`Clone: the invariant of
    line 3 of m.C is false`). Dentro un metodo si scrive `this.Clone()`: il nome nudo `Clone()` non
    vede la copia di default.
  - Una classe può definire il **metodo speciale `Clone`**, una `func` senza parametri e non generica
    (`class m.C: Clone must be a func with no parameters`): `o.Clone()` lo chiama, e così fa la copia
    profonda di un array, dict o tupla che contiene `o`. Lì il risultato deve essere un'istanza della
    classe di `o` o di una derivata, altrimenti `Clone: the result is not an instance of m.C` (un
    `Clone` ereditato che costruisce la base non va bene per la derivata: va ridefinito).
  - Un valore raggiunto più volte dall'originale si copia una volta, e un'istanza che punta a se
    stessa dà una copia che punta alla copia. La copia di una costante non è congelata.

```
class Conto
  var int saldo := 0
  var array[int] movimenti := []
  proc Init()
    ? "nuovo conto"
  end
end
class Biglietto
  var int numero := 0
  func Biglietto Clone()
    result := Biglietto()
    result.numero := numero + 1
  end
end
var Conto a := Conto()            -- nuovo conto
a.movimenti.Append(10)
var Conto b := a.Clone()          -- Init non si esegue
b.movimenti.Append(20)
? a.movimenti, " ", b.movimenti   -- [10] [10,20]
var Biglietto t := Biglietto()
? t.Clone().numero, " ", [t].Clone()[0].numero  -- 1 1
```

- **Testo:** `Print`, una `func str` senza parametri, `pure` e non generica, decide come si stampa un'istanza. Senza, resta
  `<instance of m.Punto>`.
  - La usano `?`, `??`, `Str(p)`, `p.Print()`, la stampa di un contenitore e i messaggi scelti dal programma (`raise(p)`, `assert c : p`).
  - **È anche la chiave di un dict:** `d[p]` usa il testo di `p`, quindi due istanze con lo stesso testo hanno la stessa chiave.
  - I messaggi composti dall'interprete (`value <instance of m.Punto> is not compatible with type int`) non la usano.
  - Un'istanza raggiunta di nuovo mentre si sta stampando si stampa `<instance of m.Punto>`: due istanze che si riferiscono a vicenda non
    girano all'infinito.
  - Errori alla dichiarazione: `class m.C: Print must be pure`, `Print must be a func with no parameters`; alla stampa, se il risultato non è
    una stringa: `Print: the result is not a str`.
  - `p.Print()` c'è anche senza dichiararla (sezione 2.3 di `docs/tipi in cpl2.md`); dentro un metodo si scrive `this.Print()`.

```
class Punto
  var int x := 0
  var int y := 0
  func str Print() pure
    result := "(" + Str(x) + ", " + Str(y) + ")"
  end
end
var Punto p := Punto()
p.x := 3
? p                      -- (3, 0)
? [p, p], " ", {"a": p}  -- [(3, 0),(3, 0)] {a:(3, 0)}
? "p = " + p.Print()     -- p = (3, 0)
```

- **Chiamata:** `Call`, una `func` o una `proc` non generica con i parametri che si vogliono, permette di chiamare un'istanza: `i(args)`
  è `i.Call(args)`, anche con argomenti per nome, `@v` e `x!`.
  - Senza `Call` la chiamata è l'errore `class m.C: Call not defined`.
  - Un'istanza con `Call` va dove si aspetta una funzione con quella firma: `var (int!: int!) f := Somma(10)`.
  - Se `Call` è `pure`, l'istanza si può chiamare in un contesto puro.
  - Errori alla dichiarazione: `class m.C: Call must be a func or a proc`, `Call cannot be generic`.

```
class Somma
  var int! passo := 0
  proc Init(int! passo)
    this.passo := passo
  end
  func int! Call(int! x) pure
    result := x + passo
  end
end
var Somma piu10 := Somma(10)
? piu10(5)               -- 15
var (int!: int!) f := piu10
? f(1)                   -- 11
```

- **Rilascio:** `proc Done()`, senza parametri e non generica, è chiamata quando l'oggetto non serve più: il posto per chiudere un file o
  togliersi da un elenco.
  - **Quando:** l'interprete se ne accorge alla raccolta della memoria e chiama `Done` poco dopo, all'inizio di una riga qualunque. **Il
    momento non si può prevedere.** Gli oggetti rimasti ricevono `Done` alla fine del programma, anche se finisce con un errore (non se lo si
    ferma con Ctrl-C).
  - **Subito:** `o.Done()` la chiama nel punto in cui è scritta. Il corpo gira **una volta sola** per oggetto: dopo, né un secondo `o.Done()`
    né l'interprete lo ripetono.
  - **Errori:** in un `Done` chiamato dall'interprete un errore non ferma il programma: su stderr esce `m:4: Done of m.C: <messaggio>`. Con
    `o.Done()` l'errore va a chi chiama, come sempre.
  - **Derivate:** il `Done` di una derivata sostituisce quello della base; per eseguire anche quello si scrive `inherited()`.
  - **Copie:** un `Clone()` ha il suo `Done`. Se due copie tengono la stessa risorsa, ognuna la rilascerà.
  - Se `Init` fallisce, `Done` non è chiamata. Dopo `Done` gli invarianti non si controllano. In un'istanza `const` gli attributi restano
    costanti anche per `Done`.
  - Non può stare in un `with` di classe: `Done cannot be inside a with`.
  - Errori alla dichiarazione: `class m.C: Done must be a proc with no parameters`, `Done cannot be generic`.

```
class Risorsa
  var str! nome := ""
  proc Init(str! nome)
    this.nome := nome
  end
  proc Done()
    ? "chiudo ", nome
  end
end
var Risorsa r := Risorsa("a")
r.Done()                 -- chiudo a
r.Done()                 -- niente: è già stata chiamata
```

- **Accessori:** `o.X` su un'istanza **senza** membro `X` chiama `get_X()`, e `o.X := v` chiama
  `set_X(v)`.
  - `get_X` deve essere una `func` senza parametri e `set_X` una `proc` con un parametro, con lo stesso
    tipo.
  - Se ne manca una delle due, la proprietà è `read-only` o `write-only`.
  - `X` non può essere anche un membro.

```
class Termometro
  var int n := 0
  func int get_valore()
    result := n
  end
  proc set_valore(int v)
    n := v
  end
end
var Termometro t := Termometro()
t.valore := 5
? t.valore            -- 5
```

### 1.6 Altro nel corpo della classe

- **Enum:** `enum colore rosso, verde` in una classe è un membro: si legge come `C.colore.rosso` o
  `c.colore`, e viene ereditato.
- **Costanti:** i metodi e le enum di una classe sono costanti, nella classe, nelle istanze e nelle
  derivate. `o.m := ...` dà `m: a constant cannot be assigned`. Gli attributi `var` restano
  assegnabili; gli attributi `const` no (sezione 8.2).

- **Eventi:** `event cambiato(int! nuovo)` dichiara un avviso che la classe emette chiamandolo; `proc p(int! v) observer t.cambiato` è un metodo che
  gira quando lo emette l'oggetto nell'attributo `t` (`docs/eventi in cpl2.md`). Un evento si eredita e non si ridefinisce.
- **Generatori:** un metodo func può essere un generatore, con `yield` (`docs/generatori in cpl2.md` 6).

### 1.7 La classe come tipo

Una classe è un tipo: `var Punto p`, i parametri `(Punto q)`, `is`.

- Un'istanza appartiene alla sua classe, alle classi da cui deriva (anche indirettamente) e a quelle di
  cui dichiara la conformità (sezione 6).
- `nil` è accettato in una variabile `Punto` (non in `Punto!`), ma `(nil is Punto)` è `false`.
- Con `--typecheck` un'assegnazione di un'istanza di un'altra classe è rifiutata. Il messaggio usa la
  forma lunga `<class modulo.Punto>`.

### 1.8 Metodi con il corpo separato

Un metodo dichiarato con `...` in fondo alla firma ha il corpo dopo l'`end` della classe, al livello
del modulo, ripreso con `... proc Classe.metodo` o `... func Classe.metodo`
(`docs/parametri in cpl2.md`, sezione 2.5):

```
class Conto
  var int! saldo := 0
  proc versa(int! n) n > 0 >> saldo = old.saldo + n ...
  func bool vuoto() pure ...
  with saldo > 0 Attivo
    proc preleva(int! n) ...
  end
end

... proc Conto.versa
  saldo := saldo + n
end

... func Conto.vuoto
  result := saldo = 0
end

... proc Conto.preleva
  saldo := saldo - n
end

var Conto c := Conto()
c.versa(10)
c.preleva(3)
? c.saldo, " ", c.vuoto()     -- 7 false
```

- Nel corpo vale tutto quello che vale dentro la classe: attributi e metodi con il nome nudo, `this`,
  `inherited`, i membri `local`, i nomi bloccati (sezione 1.4).
- Si scrive solo il nome della classe e del metodo: niente parametri di tipo (`... proc pila.metti` per
  `class [T] pila`, con `T` usabile nel corpo) e niente stato (`preleva` controlla `Attivo` perché è
  dichiarato lì).
- La classe è quella che contiene la dichiarazione: un metodo soltanto ereditato, o di una classe di un
  altro modulo, è `C.m is not declared with '...'`.

### 1.9 Attributi con il nome deciso a runtime

Ogni istanza ha tre metodi per raggiungere un attributo **già dichiarato** con il nome in una stringa. Servono a chi riempie o
legge oggetti di classi che non conosce, per esempio con le colonne di una tabella.

| chiamata | vale come |
|---|---|
| `o.LoadAttr(name)` | `o.x`, con `x` il testo di `name`. Di un metodo dà il metodo legato all'istanza, che si può chiamare |
| `o.StoreAttr(name, value)` | `o.x := value`. Su un metodo è un errore |
| `o.AttrType(name)` | il tipo con cui `x` è dichiarato: un valore da usare con `is`, `switch type`, `Str`. `nil` se è `any` |

```
class Persona
  var int id
  var str nome
  var float saldo := 0.0
  func str saluto() pure
    result := "ciao " + nome
  end
end
proc riempi(any o, dict[any] riga)
  for each any v, str colonna in riga
    o.StoreAttr(colonna, v)
  end
end
var Persona p := Persona()
riempi(p, {"id": 7, "nome": "Anna", "saldo": 12})
? p.id, " ", p.nome, " ", p.saldo                  -- 7 Anna 12.0
var str quale := "nome"
? p.LoadAttr(quale), " ", p.LoadAttr("saluto")()   -- Anna ciao Anna
var any t := p.AttrType("id")
? t, " ", is("sette", t)                           -- int false
```

- **Il resto è uguale a `o.x`:** accessori, stati, deleghe, eventi e invarianti valgono, con gli stessi errori. `AttrType` di un accessore
  è il tipo del risultato di `get_x`, o del parametro di `set_x` se c'è solo quello.
- **Il tipo si controlla sempre**, anche senza `-c`: `p.StoreAttr("id", "sette")` è `id: value sette is not compatible with type int`, e `id`
  non cambia.
- **Non creano attributi:** un nome che manca è `name 'cognome' not found in istance of class m.Persona`. Un nome `local` resta non
  raggiungibile, anche con `this.LoadAttr`. Nemmeno `Clone` e `Print` si raggiungono, se la classe non li dichiara.
- `AttrType` di un metodo, di uno stato o di un enum è `saluto is not an attribute of m.Persona`.
- **Solo sulle istanze:** non sulle classi né sui moduli, e non da un altro processo con `ipc`. In un metodo si scrive `this.LoadAttr(n)`.
- **Nessuna classe può dichiararli:** `'LoadAttr' is a method of every instance and cannot be declared in a class`. Fuori dalle classi i tre
  nomi sono liberi.
- `LoadAttr` e `AttrType` sono puri, `StoreAttr` no.

Quando il nome si conosce si scrive `o.x`: è più veloce, e `verify` lo controlla. Con un nome qualunque `verify` non può dire se
l'attributo c'è (`docs/verify in cpl2.md` 5.4).

---

## 2. Derivazione

`class B(A)` dichiara `B` derivata da `A`. `B` **eredita** tutti i membri di `A` (attributi, metodi,
enum), compresi quelli che `A` ha ereditato a sua volta.

```
class Animale
  var str nome := "?"
  proc Init(str nome)
    this.nome := nome
  end
  func str verso()
    result := "..."
  end
  func str descrivi()
    result := nome + " fa " + verso()
  end
end
class Cane(Animale)
  func str verso()
    result := "bau"
  end
end

? Cane("Fido").descrivi()        -- Fido fa bau
```

`Cane` eredita `nome`, `Init` e `descrivi`, e **ridefinisce** `verso`.

### 2.1 Cosa si può ridefinire

| nella derivata | nella base | esito |
|---|---|---|
| metodo `p` | metodo `p` | ridefinizione: vale quello della derivata |
| attributo `x` | attributo `x` | errore: `attribute 'x' already defined in base class m.A` |
| attributo `p` | metodo `p` | errore: `'p' is a method in base class m.A and cannot be redefined as an attribute` |
| metodo `x` | attributo `x` | errore: `attribute 'x' already defined in base class m.A` |

Il metodo della derivata deve tenere la **firma** di quello della base, a meno che la base non sia `not liskov`
(sezione 2.4); il tipo di un attributo si può restringere con `redef` (sezione 2.5). Tre altre regole, controllate come
quelle alla fine della classe, valgono sempre:

- un metodo `pure` si ridefinisce solo con un metodo `pure` (sezione 8.4);
- un metodo generico si ridefinisce solo con un metodo generico, con gli stessi generi di parametri
  e vincoli uguali o più larghi (sezione 7.4);
- una ridefinizione non può stare dentro uno stato (sezione 9): può solo allargare lo stato, quindi
  `class m.D: p redefines a method inside a with: a redefinition can only widen the state`.

### 2.2 Dispatch dinamico

Un metodo della base che chiama un altro metodo per nome ottiene la versione della **classe
dell'istanza**. Nell'esempio sopra `Animale.descrivi` chiama `verso()`, e su un `Cane` risponde
`Cane.verso`. È questo che rende utile la ridefinizione.

### 2.3 La derivata è anche la base

```
var Animale a := Cane("Rex")     -- ammesso anche con --typecheck
? (a is Cane), " ", (a is Animale)  -- true true
```

### 2.4 La stessa firma, o `not liskov`

Chi ha in mano un `Animale` può contare su quello che `Animale` promette, anche se l'oggetto è di una classe derivata. Per
questo una ridefinizione tiene la firma del metodo della base:

- una `proc` resta `proc`, una `func` resta `func`;
- gli stessi parametri, nello stesso ordine, con lo stesso nome, lo stesso tipo e lo stesso modo (`@`, `...`, `*`); un
  parametro con un valore di default lo deve avere ancora, anche diverso;
- il risultato può essere di un tipo **più stretto** (`Erba!` al posto di `Cibo!`);
- si possono **aggiungere** parametri in fondo, se chi non li passa non sbaglia: con un default, variadici, o di un tipo che
  accetta `nil`.

`Init` è fuori dalle regole. Di un metodo generico si confrontano nomi, numero e modo dei parametri, non i tipi.

Qualche volta però il mondo non è fatto così: una mucca è un animale, ma non mangia tutto quello che un animale può mangiare.
La classe base lo dice con `not liskov` in fondo all'intestazione, dopo le basi e `<I>`, e le derivate possono restringere:

```
class Cibo
end
class Erba(Cibo)
end
class Animale not liskov
  proc Mangia(Cibo c)
    ? "mangia"
  end
end
class Mucca(Animale)
  proc Mangia(Erba c)
    ? "rumina"
  end
end

var Animale a := Mucca()
a.Mangia(Erba())                 -- rumina
a.Mangia(Cibo())                 -- con -c: c: value <instance of m.Cibo> is not compatible with type <class m.Erba>
```

Il prezzo è l'ultima riga: una chiamata giusta per i tipi scritti può fallire quando il programma gira. `verify` elenca quelle
a rischio (`docs/verify in cpl2.md` 5.4).

Senza `not liskov` su `Animale`, la dichiarazione di `Mucca` è un errore, anche senza `-c`:

```
class m.Mucca: Mangia does not keep the signature of m.Animale.Mangia: parameter c is m.Erba, not m.Cibo (allowed only if m.Animale is 'not liskov')
```

La regola completa: un membro è **vincolato** se almeno una delle classi sopra che ce l'hanno non è `not liskov`. Quindi:

- `Mucca` chiude di nuovo quello che `Animale` lasciava aperto: una `Frisona(Mucca)` deve prendere un `Erba c`, a meno che anche
  `Mucca` sia `not liskov`;
- una classe `not liskov` sotto una normale apre solo i membri nuovi: quelli ereditati li ha promessi un'altra.

Al posto di `not liskov` si può scrivere `liskov`: `class Conto liskov` è la stessa cosa di `class Conto`, ma dice a chi legge
che la scelta è voluta. Riguarda i membri che la classe lascia alle sue derivate, non quelli che lei stessa ridefinisce:
`class Mucca(Animale) liskov` può ancora restringere `Mangia`, perché `Animale` è `not liskov`; non possono più farlo le
derivate di `Mucca`. Un'altra parola è un errore: `only 'liskov' or 'not liskov' is allowed here, not 'liskow'`.

`liskov` non è una parola riservata: vale solo lì. Le classi di un `.pcd` compilato prima di questa regola restano aperte, e
non si controllano.

**Promettere un membro alla volta.** Mentre si esplora, non si capisce tutto alla stessa velocità. In una classe `not liskov` si può
scrivere `liskov` su un solo membro: per quello vale la regola normale, gli altri restano aperti. Dopo `liskov` e dopo `not liskov`
può esserci un motivo, `: "testo"`, come nei messaggi di `assert` e `pre`:

```
class Riga
end
class RigaPrezzo(Riga)
end
class Documento not liskov : "le righe non si conoscono ancora"
  var int! numero := 0
  var str cliente liskov
  proc Numera(int! n) liskov : "il numero è fiscale"
    post numero = n
    numero := n
  end
  proc Aggiungi(Riga! r)
  end
end
class Fattura(Documento)
  proc Aggiungi(RigaPrezzo! r)             -- ammesso: Aggiungi è ancora aperto
  end
  proc Numera(str! n)                      -- errore
  end
end
```

```
m:20: class m.Fattura: Numera does not keep the signature of m.Documento.Numera: parameter n is str!, not int! (Numera is 'liskov' in m.Documento: il numero è fiscale)
```

- Nei metodi `liskov` sta fra i modificatori, dopo i parametri, con `local`, `pure`, `reads`..., in qualunque ordine; negli
  attributi dopo la lista, e vale per tutti i nomi della lista. Un metodo promesso tiene firma e `post`, un attributo promesso
  non si può restringere con `redef` (`class m.B: redef x: x is 'liskov' in m.A`).
- In una classe normale tutto è già promesso: `liskov` su un membro si può scrivere, e serve solo a dare il motivo. Il contrario,
  `not liskov` su un membro, non c'è: chi usa una classe normale non deve cercare le eccezioni fra i metodi.
- Il motivo è una costante stringa. Quello di `not liskov` lo mostra `verify`, accanto alla chiamata che non può dimostrare.
- `Init` non si promette (`Init cannot be 'liskov'`), e fuori da una classe la parola è un errore (`'liskov' is allowed only on a member of
  a class`). Se la condizione della freccia comincia con una variabile che si chiama `liskov`, va fra parentesi.

Con la firma si tengono anche i `post`: una ridefinizione deve rispettare quelli della base (`docs/contratti in cpl2.md` 8.1).

### 2.5 Restringere un attributo: `redef`

Un attributo ereditato non si dichiara di nuovo, ma una derivata può dargli un tipo più stretto con `redef`, se la classe che lo
dichiara è `not liskov` e non ha promesso proprio quell'attributo (`liskov`, 2.4):

```
class Persona not liskov
  var Persona compagno
  proc Entra(Persona p)
    compagno := p
  end
end
class Uomo(Persona)
  redef Uomo compagno
end

var Persona p := Uomo()
p.Entra(Uomo())
? is(p.compagno, Uomo)           -- true
p.Entra(Persona())               -- con -c: compagno: value <instance of m.Persona> is not compatible with type <class m.Uomo>
```

- L'attributo è lo stesso, non uno nuovo: cambia solo il tipo, per tutte le scritture su un `Uomo`, anche quelle dei metodi della
  base. Il controllo c'è con `-c`, come per ogni assegnazione.
- `redef T a, b` ne restringe più d'uno. Non prende un valore iniziale: quello della base resta, e con `-c` deve andare bene
  anche per il tipo nuovo.
- Il tipo nuovo deve essere un sottotipo di quello della base (`class m.B: redef x: str is not a subtype of int, its type in m.A`).
  In una classe generica può nominare i parametri: `redef T valore`.
- Lo stesso attributo arrivato da due basi con tipi diversi va ristretto nella derivata: `class m.C: attribute 'x' has different
  types in m.A and m.B: narrow it with redef`.
- Non si può mettere in un `with` di classe. `redef` non è riservata: vale solo all'inizio di una riga del corpo di una classe.

---

## 3. Chiamare la versione della base: `inherited`

Una derivata che ridefinisce un metodo spesso vuole **estendere** la versione della base, non
sostituirla. In un metodo ci sono due forme:

| forma | significato |
|---|---|
| `inherited(args)` | la versione della base **dello stesso metodo** in cui si è |
| `inherited.m(args)` | il metodo `m` della base, anche se la classe lo ridefinisce |

Entrambe girano sull'**istanza corrente**. Accettano argomenti posizionali, per nome, `@v` e `x!`. Una
`func` restituisce il suo risultato.

```
class Cucciolo(Cane)
  func str verso()
    result := inherited() + " (piano)"            -- Cane.verso
  end
  func str descrivi()
    result := "il cucciolo " + inherited.descrivi()  -- Animale.descrivi
  end
end

? Cucciolo("Rex").descrivi()     -- il cucciolo Rex fa bau (piano)
```

`Animale.descrivi`, chiamato con `inherited.descrivi()`, chiama a sua volta `verso()`: il dispatch resta
dinamico e risponde `Cucciolo.verso`.

### 3.1 Il costruttore della base

```
class Persona
  var str nome
  proc Init(str nome)
    this.nome := nome
  end
end
class Studente(Persona)
  var int matricola
  proc Init(str nome, int matricola)
    inherited(nome)                    -- Persona.Init
    this.matricola := matricola
  end
end
var Studente s := Studente("Anna", 123)
? s.nome, " ", s.matricola            -- Anna 123
```

### 3.2 Quale base: quella della classe in cui è scritto

`inherited` si risolve sulla classe **in cui il metodo è scritto**, non su quella dell'istanza. Con
`A ← B ← D`:

```
class A
  func float area()
    result := 1.0
  end
end
class B(A)
  func float area()
    result := inherited.area() + 1.0     -- scritto in B: la base e' A
  end
end
class D(B)
end
? D().area()      -- 2.0
```

`D().area()` esegue `B.area`. Se `inherited` si risolvesse sulla classe dell'istanza (`D`), la sua base
sarebbe `B` e `B.area` richiamerebbe sé stesso all'infinito.

Il metodo trovato in una base è la versione **visibile in quella base**: propria, o ereditata dal
nonno. Una classe e la sua base possono stare in moduli diversi (`class M(m.A)`).

### 3.3 Errori

| situazione | errore |
|---|---|
| `inherited` fuori da un metodo (modulo, func del modulo, inizializzatore di attributo) | compilazione: `inherited outside a method` |
| `inherited` in una classe senza basi | compilazione: `inherited in a class without base classes` |
| nessuna base ha il metodo | runtime: `inherited: no base class of m.B defines q` |
| il nome nella base è un attributo (`inherited.x`) | runtime: `inherited: x is not a method` |
| due basi hanno metodi diversi con quel nome | runtime: `inherited: p is ambiguous in m.C: call A1.p or A2.p` (sezione 4.1) |

---

## 4. Ereditarietà multipla

Una classe può avere più basi: `class C(A, B)`. Eredita i membri di tutte, con queste regole:

| il nome arriva da | esito |
|---|---|
| una sola base | si eredita |
| due basi, **la stessa definizione** (arrivata per due strade) | si eredita una volta: nessun conflitto |
| due basi, due **metodi diversi** | errore, **a meno che `C` lo ridefinisca**: `method 'p' inherited from A and B must be redefined in the class` |
| due basi, due **attributi diversi** | errore: `attribute 'x' inherited from both A and B` |
| due basi, un metodo e un attributo | errore: `'x' inherited from A and B as both a method and an attribute` |

Un'istanza di `C` appartiene sia ad `A` che a `B` (`is`, `--typecheck`).

### 4.1 Scegliere la base: la chiamata qualificata `X.m`

Se `C` ridefinisce `p` e due basi hanno ciascuna il suo `p`, `inherited(...)` non sa quale versione
chiamare ed è un errore. Il messaggio suggerisce la soluzione: **qualificare con il nome della base**.

In un metodo di `C`, `X.m(args)` chiama sull'istanza corrente la versione di `m` della base `X`, quando:

- `X` è scritto **nell'elenco delle basi** di `C` (anche con il punto: `class C(m.A)` → `m.A.f()`);
- `X` **non è un nome locale** del metodo. Una variabile o un parametro con quel nome restano una
  variabile.

`X.m` senza chiamata è il metodo legato all'istanza (`var any f := X.m`).

Fuori da questi casi `X.m` è l'accesso alla classe di sempre: nel modulo, negli inizializzatori, in una
classe che non ha `X` fra le basi **dirette**. Un antenato non diretto non qualifica: si raggiunge
attraverso la base che lo contiene.

Errori della forma qualificata: `inherited: m.X does not define q`, `inherited: x is not a method`.

---

## 5. Il diamante

Il diamante si forma quando due basi di una classe derivano a loro volta da una base comune:

```
            Dispositivo
            /         \
      Stampante     Scanner
            \         /
          Multifunzione
```

```
class Dispositivo
  var int accensioni := 0
  var str stato := "spento"
  proc accendi()
    accensioni := accensioni + 1
    stato := "acceso"
    ? "Dispositivo.accendi"
  end
  func str info()
    result := "dispositivo " + stato
  end
end
class Stampante(Dispositivo)
  proc accendi()
    inherited()
    ? "Stampante: carta pronta"
  end
end
class Scanner(Dispositivo)
  proc accendi()
    inherited()
    ? "Scanner: lampada calda"
  end
end
class Multifunzione(Stampante, Scanner)
  proc accendi()                     -- obbligatorio: Stampante e Scanner hanno due accendi diversi
    Stampante.accendi()
    Scanner.accendi()
  end
end

var Multifunzione m := Multifunzione()
m.accendi()
? m.accensioni
? m.info()
```

Output:

```
Dispositivo.accendi
Stampante: carta pronta
Dispositivo.accendi
Scanner: lampada calda
2
dispositivo acceso
```

Cosa succede nel diamante:

1. **Gli attributi della base comune esistono una volta sola.** `accensioni` e `stato` arrivano a
   `Multifunzione` per due strade, ma sono la stessa definizione: l'istanza ha **un** `accensioni`. Per
   questo arriva a 2.
2. **I metodi non ridefiniti arrivano una volta sola.** `info` viene da `Dispositivo` per due strade, è
   lo stesso metodo, e non serve ridefinirlo.
3. **I metodi ridefiniti nei due rami vanno ridefiniti.** `Stampante.accendi` e `Scanner.accendi` sono
   diversi: senza un `accendi` in `Multifunzione` la classe non si crea.
4. **`inherited()` è ambiguo**, e si sceglie con la chiamata qualificata:

   ```
   class MF2(Stampante, Scanner)
     proc accendi()
       inherited()
     end
   end
   -- inherited: accendi is ambiguous in m.MF2: call Stampante.accendi or Scanner.accendi
   ```
5. **Il metodo della base comune può girare due volte.** Nell'esempio `Dispositivo.accendi` viene
   eseguito sia dal ramo di `Stampante` che da quello di `Scanner`. È il comportamento di C++ e di
   Eiffel, mentre Python lo evita con un ordine di risoluzione (C3) e un `super()` cooperativo. In
   cpl2 sta a chi scrive la classe in fondo decidere: per esempio chiamare `Stampante.accendi()` e,
   per lo scanner, un metodo che non risale alla base comune.
6. **Gli inizializzatori girano una volta per classe**, dalle basi alla derivata:

   ```
   class D0
     var int a := traccia("D0")
   end
   class D1(D0)
     var int b := traccia("D1")
   end
   class D2(D0)
     var int c := traccia("D2")
   end
   class D3(D1, D2)
     var int d := traccia("D3")
     proc Init()
       ? "Init di D3"
     end
   end
   var D3 x := D3()
   ```
   Output:
   ```
   inizializzo D0
   inizializzo D1
   inizializzo D2
   inizializzo D3
   Init di D3
   ```
   `D0` è inizializzato una volta sola, anche se è la base di due basi. Gli `Init` invece sono metodi:
   se `D1.Init` e `D2.Init` chiamano entrambi `inherited(...)`, `D0.Init` gira due volte (punto 5).

---

## 6. Conformità a un'interfaccia: `<I>`

`class Q <I>` dichiara che `Q` **è un** `I` senza ereditare niente da `I`. È un contratto nominale:

- `Q` deve avere **ogni nome esposto** di `I`, propri o ereditati. Altrimenti, alla creazione della classe:
  `class m.Rotto does not implement m.Forma.area`;
- non servono i membri `local` di `I`, che da fuori non si vedono, né `Init` e `Done`, che servono a creare e rilasciare un `I`,
  non a usarlo. `Clone` e `Print`, se `Q` non li scrive, sono quelli che ogni istanza ha già;
- non serve il parametro di tipo di un'interfaccia generica: `class Q <Cella[int]>` non deve avere un `T`;
- un nome esposto da `I` dev'essere esposto anche in `Q`: `class m.Q: x is local, but m.Forma exposes it`;
- `Q` **non eredita** niente da `I`: né attributi, né metodi, né valori iniziali;
- un'istanza di `Q` appartiene a `I` per `is` e per `--typecheck`, quindi si può usare dove si aspetta
  un `I`.

```
class Forma
  func float area()
    result := 0.0
  end
  var str nome
end
class Quadrato <Forma>
  var float lato := 2.0
  var str nome := "quadrato"
  func float area()
    result := lato * lato
  end
end

var Forma f := Quadrato()
? f.area(), " ", f.nome            -- 4.0 quadrato
? (f is Forma), " ", (f is Quadrato)   -- true true
```

Regole:

- **Transitiva sugli antenati.** `class Impl <Media>`, con `Media(Base)`, rende un `Impl` anche un
  `Base`.
- **Ereditata dalle derivate.** Una derivata di `Quadrato` è una `Forma` anche senza scriverlo.
- **Combinabile con le basi.** `class C(A, B) <I, J>`: prima le basi, poi le interfacce.
- **Controlla anche le firme.** `Q.area` deve tenere la firma di `Forma.area` e un attributo deve avere lo stesso tipo, con le
  regole della sezione 2.4: `class m.C: attribute x is str, not int as in m.I (allowed only if m.I is 'not liskov')`. Con
  un'interfaccia `not liskov` contano solo i nomi.
- **Chiede anche i `post`** dei metodi di `I` (`docs/contratti in cpl2.md` 8.1), tranne quelli che nominano un membro `local`
  di `I`: `Q` non ce l'ha.
- **Un `local` non vincola.** `Q` può usare lo stesso nome di un `local` di `I` per un'altra cosa, con un altro tipo.
- **Nominale.** Una classe con gli stessi membri ma senza `<Forma>` non è una `Forma`.

### 6.1 La delega: `delegate`

`<I>` obbliga a scrivere ogni membro di `I`. Se la classe contiene un oggetto che li ha già, basta dirlo: un attributo dichiarato
`delegate` dà alla classe i membri di `I` che lei **non** scrive. È il modo di fare un decoratore, un proxy o un adattatore
(manuale completo: `docs/delega in cpl2.md`).

```cpl2
class Finestra
  var int! width := 100
  proc disegna()
    ? "finestra ", width
  end
  proc ridisegna()
    disegna()
  end
end
class ConScrollbar <Finestra>
  var Finestra! f delegate
  proc Init(Finestra! w)
    f := w
  end
  proc disegna()
    f.disegna()
    ? "barra"
  end
end
class ConBordo <Finestra>
  var Finestra! f delegate
  proc Init(Finestra! w)
    f := w
  end
  func int! get_width()
    result := f.width + 10
  end
end

var Finestra w := Finestra()
var ConScrollbar s := ConScrollbar(w)
s.disegna()
s.width := 200                  -- è l'attributo di w
? w.width, " ", s.width
s.ridisegna()                   -- ridisegna è di w: niente barra
var Finestra! b := ConBordo(s)
? b.width
b.width := 50                   -- senza set_width: va al delegato
? b.width, " ", w.width
```

```output
finestra 100
barra
200 200
finestra 200
210
60 50
```

Attenzione a `this`. **In un metodo inoltrato `this` è il delegato**, non il decoratore: `s.ridisegna()` vale `s.f.ridisegna()`,
quindi il `disegna()` che parte è quello di `Finestra`, senza la barra. Nei metodi scritti in `ConScrollbar`, `this` è la
`ConScrollbar`. Chi vuole la barra anche lì scrive `ridisegna()` nel decoratore.

Regole:

- **Serve l'interfaccia.** Si inoltrano solo i membri che `<I>` chiede (la regola è quella sopra); gli altri si raggiungono con
  `s.f.nome`. Senza `<...>`: `class m.C: the delegate f needs an interface: class C <...>`.
- **Il tipo è una classe**, con o senza `!`. Non serve che dichiari `<I>`: conta che abbia i membri. Con `any`, un'unione o altro:
  `the type of the delegate f is any, not a class`.
- **Vince la classe.** Un membro scritto in lei o ereditato da una sua base non si inoltra.
- **Più delegati** sono ammessi: ognuno dà i suoi membri. Se uno stesso membro è in due e la classe non lo scrive:
  `class m.C: x of m.I is in the classes of two delegates, a and b`. L'ordine non decide mai.
- **Gli attributi non si copiano.** `s.width` legge e scrive quello di `f` in quel momento; se `f` cambia, cambia anche `s.width`.
- **`get_x` e `set_x`** nella classe prendono il posto dell'attributo inoltrato `x`; la metà che manca va al delegato. Il tipo deve
  restare quello: `get_x is str!, not int! as attribute x of m.I`.
- **I nomi nudi non cambiano.** Nei metodi della classe si scrive `f.width` o `this.width`, non `width`.
- **Metodi speciali.** `Eq`, `Slice`, `Storeslice`, `Multislice`, `Multistoreslice` e `Call` si inoltrano come gli altri. `Init`, `Done`,
  `Clone` e `Print` no: sono della classe.
- **Enum e stati.** `s.tono.scuro` è l'enum di `I`. Uno stato con nome vale quando vale per il delegato: `s.Visibile`,
  `s is Finestra.Visibile`.
- **Contratti.** Un metodo inoltrato controlla i suoi contratti sul delegato, e poi i `post` di `I` anche sul decoratore: un `get_width`
  che dà sempre 5 non mantiene `post width = old.width + n`. Una chiamata o una scrittura da fuori controlla anche gli invarianti
  del decoratore.
- **Derivate.** Una derivata inoltra quello che inoltra la base; può ridefinire un metodo inoltrato (`inherited()` lo raggiunge), non
  un attributo: `'x' is forwarded by base class m.C and cannot be redefined`.
- **A runtime.** Con il delegato a `nil`: `width: the delegate f of m.C is nil`. Con un giro di delegati (`s.f := s`):
  `width: the delegates of m.C form a cycle`.

Un **evento** di `I` non si inoltra: `C` lo dichiara, e se vuole ripetere quello del delegato lo osserva (`docs/eventi in cpl2.md` 5).

`delegate` va dopo la lista del `var`, con `local` e `const` in qualunque ordine e dopo il valore iniziale: `var Lista! l := Lista()
local delegate`. Fuori da una classe o dentro un `with` è un errore del compilatore. Non è una parola riservata.

Un `get_x` può fare qualunque lavoro, ma chi legge `w.width` si aspetta di leggere un attributo: se cambia qualcosa che si vede da
fuori, `verify` lo segnala (`docs/verify in cpl2.md` 5.5).

### 6.2 Derivazione e conformità a confronto

| | `class B(A)` | `class B <A>` |
|---|---|---|
| `B` è un `A` (`is`, `--typecheck`) | sì | sì |
| `B` riceve i membri di `A` | sì | no, salvo quelli di un delegato |
| `B` deve avere i nomi esposti di `A` | (li ha, ereditati) | sì, scritti o ereditati da una base |
| conflitti di nomi fra più `A` | regole della sezione 4 | nessuno: niente si eredita |
| `inherited` e `A.m(...)` raggiungono `A` | sì | no |

### 6.3 Classi da scorrere: `Iterable`

`Iterable[T]` è un'interfaccia predefinita: una classe che la dichiara si usa in un `for each`.

```
class [T] Iterable
  func T Next() abstract          -- il prossimo elemento
  func bool Eof() abstract        -- true se non ce ne sono altri
  proc Close() abstract           -- basta così
end
```

```cpl2
class Conto <Iterable[int]>
  var int! n, fino
  proc Init(int! f)
    n := 0
    fino := f
  end
  func int! Next()
    n := n + 1
    result := n
  end
  func bool! Eof()
    result := n >= fino
  end
  proc Close()
    fino := n
  end
end
? [x * x for each int! x in Conto(5) with x <> 3]

var Conto! c := Conto(10)
for each int! x in c until x = 2
  ?? x, " "
end
for each int! x in c                  -- riprende da dove era arrivato
  ?? x, " "
  if x = 4
    c.Close()                         -- finisce prima
  end
end
? c.Eof()

func [T] int! quanti(Iterable[T]! r)
  result := 0
  for each T x in r
    result := result + 1
  end
end
func str! nomi() generator
  yield "Anna"
  yield "Bruno"
end
? quanti(Conto(3)), " ", quanti(nomi())
```

```
[1,4,16,25]
1 2 3 4 true
3 2
```

- **Il ciclo** a ogni giro chiama `Eof()` e, se è falso, `Next()`. Vale anche nelle comprensioni, in `all` ed `exists` e nel `for each` parallelo. `nil` è un elemento come gli altri.
- **Conta la dichiarazione.** Una classe con `Next` ed `Eof` che non scrive `<Iterable[...]>` non si scorre: `for each on a non-iterable value: <instance of m.C>`.
- **La posizione sta nell'oggetto.** Un secondo ciclo continua dal punto in cui è arrivato il primo, e due cicli annidati sullo stesso oggetto si dividono gli elementi.
- **`Close()` la chiama chi vuole finire prima**, anche dentro il ciclo; il `for each` non la chiama mai. Dopo `Close()`, `Eof()` deve dare `true`. Chi non ha niente da chiudere scrive una proc vuota.
- **Niente chiave**: `for each v, k` è l'errore `k: an Iterable has no key`.
- **Come tipo**, `Iterable[T]` accetta anche valori che non sono istanze: i `generator[T]`, e `file.File`, `file.MemFile` e `file.Pipe`, che sono `Iterable[str]` e danno le loro righe. Array e dict no: non hanno `Next`.
- **`Iterable[Derivata]` non è un `Iterable[Base]`** se è una classe a dichiararlo, come per ogni classe generica (capitolo 7); un generatore invece sì.
- `Eof` conviene dichiararlo `bool!`: se dà `nil` il ciclo è un errore, `for each: Eof: the result is not a bool: nil`.

Una classe che contiene un array è più semplice da scorrere con un metodo generatore, o con l'array stesso: `for each r in ordine.righe`. Un programma che dichiara un suo `Iterable` usa il suo, e `for each` non lo riconosce.

---

## 7. Classi generiche

Il manuale completo dei generici (classi, funzioni, metodi, inferenza) è `docs/generici in cpl2.md`.
Una classe può avere **parametri di tipo**, scritti fra `[` e `]` dopo `class`:

```
class [T] pila
  var array[T] elementi := []
  proc metti(T x)
    elementi.Append(x)
  end
  func T togli()
    result := elementi.Remove(elementi.Len - 1)
  end
end
var pila[int] p := pila[int]()
p.metti(1)
p.metti(2)
? p.togli(), " ", p, " ", p.T          -- 2 <instance of m.pila[int]> int
```

### 7.1 Template e istanziazione

- **Template.** `pila` da sola è un **template**, non una classe: si stampa `<generic class m.pila[T]>`
  e il suo corpo non gira alla dichiarazione.
- **Istanziazione.** `pila[int]` è una classe vera: il corpo gira la prima volta che serve, con `T`
  uguale a `int`. Così `elementi` è un `array[int]` marcato, il parametro di `metti` è un `int` e,
  con `-c`, `p.metti("a")` è un errore.
- **Identità.** Le istanziazioni sono in cache: `pila[int]` scritto due volte è la stessa classe.
  Il nome dell'istanziazione scrive le classi argomento nella forma `m.punto`, anche dentro un tipo
  composto: `<class m.pila[m.punto]>`, `<class m.pila[array[m.punto]]>`.
  `pila[int]` e `pila[any]` sono classi diverse e non derivano l'una dall'altra (nessuna varianza).
- **`T` è un membro costante** dell'istanziazione: `p.T` e `pila[int].T` valgono `int`, `T` compare
  in `Dict` e non si può assegnare.

Si istanzia ovunque serve un tipo e nelle espressioni:

| scrittura | dove |
|---|---|
| `var pila[int] p`, `proc f(pila[str] q)`, `array[pila[int]]` | come tipo |
| `class C(pila[int])`, `class C <pila[int]>` | come base o conformità |
| `pila[int]()`, `pila[punto]()`, `coppia[int, str]()` | in un'espressione |

In un'espressione l'argomento può essere un tipo che comincia con una parola riservata (`int`,
`array[str]`, `tuple[...]`...) o un nome che vale un tipo (`pila[punto]`). Unioni, `T!`, `with` e
firme si passano attraverso un alias: `type pila[int|str] misto`, poi `misto()`.

Usare il template senza argomenti è un errore (`class m.pila is generic: give its type arguments`),
come darne il numero sbagliato o darli a una classe normale (`class m.C is not generic`).

### 7.2 `T` nei metodi

Nei metodi `T` è sempre quello della classe **in cui il metodo è scritto**, anche su un'istanza di
una derivata che ha un suo `T`, o che eredita da due generiche:

```
class [T] A
  func any ta()
    result := T
  end
end
class [T] B
  func any tb()
    result := T
  end
end
class C(A[int], B[str])
end
var C c := C()
? c.ta(), " ", c.tb()                   -- int str
```

### 7.3 Ereditarietà e vincoli

- **Basi istanziate.** Una classe generica può derivare da un'istanziazione, anche con i propri
  parametri: `class [T] pila_contata(pila[T])`. Una classe normale eredita i parametri della base
  come membri: `class pila_int(pila[int])` ha `T` uguale a `int`. `inherited` e la chiamata
  qualificata `pila.metti(x)` funzionano anche qui.
- **Vincoli.** `[T<ordinabile>]` accetta solo argomenti di tipo che sono sottotipi di `ordinabile`:
  `ordinabile` stessa, le classi che ne derivano, anche indirettamente, e quelle conformi
  (`class c <ordinabile>`). Con un vincolo `pila[int]` vanno bene `pila[int]` e le classi che ne
  derivano, non `pila[any]`. Un'unione come argomento va bene solo se ogni alternativa rispetta il
  vincolo. Un argomento diverso è un errore all'istanziazione: `class m.lista: int does not satisfy
  the constraint m.ordinabile of T`, `class m.lista: m.numero|m.altro does not satisfy ...`. Le
  regole per ogni genere di tipo sono in `docs/generici in cpl2.md`, sezione 7.1.
- **Ricorsione.** Una classe generica può usare sé stessa: `class [T] nodo` con dentro `var nodo[T]
  prossimo`.

### 7.4 Metodi generici

Anche un metodo può avere parametri di tipo, come una func del modulo (`docs/tipi in cpl2.md`,
sezione 6.1). Gli argomenti di tipo si scrivono o si lasciano inferire dai valori:

```
class scatola
  var str U := "campo"
  func [U] U primo(array[U] a)
    result := a[0]
  end
  func [U] bool e(any v)
    result := (v is U)
  end
end
var scatola s := scatola()
? s.primo[int]([7, 8])                 -- 7
? s.e[str](1), " ", s.U                -- false campo
? s.primo                              -- <generic func m.scatola.primo[U]>
? s.primo(["x"])                       -- x: U = str, inferito
```

- **`U` nel corpo** vale l'argomento, anche se la classe ha un campo `U`. In una classe generica il
  metodo vede sia `T` della classe sia i suoi parametri: `class [T] B` con `proc [U] p()` dentro.
- **Ridefinizione:** un metodo generico si ridefinisce con un metodo generico. Ridefinirlo con un
  metodo normale (o il contrario) è un errore alla fine della classe: `class m.B: f is generic in
  m.A but not in m.B`.
- **Ricorsione:** `m[U](x)` (o `m(x)`, inferito) nel corpo chiama il metodo dell'istanza, quindi la
  versione ridefinita in una classe derivata.
- **`inherited`:** in un metodo generico `inherited(x)` chiama la versione della base con gli stessi
  argomenti di tipo; altrove si scrivono o si inferiscono: `inherited.m[str](x)`, `A.m("w")`.
- **Metodi speciali:** `Init`, `Slice`, `Storeslice`, `Multislice`, `Multistoreslice`, `Eq`, `Clone`, `Print`, `Done`, `Call`
  e gli accessori `get_x`/`set_x` non possono essere generici (`class m.C: Init cannot be generic`).

---

## 8. Modificatori dei membri

### 8.1 Metodi astratti: `abstract`

```
class Forma
  func float area() abstract
  func float doppia()
    result := 2 * area()
  end
end
class Quadrato(Forma)
  var float lato := 2.0
  func float area()
    result := lato * lato
  end
end
? Quadrato().doppia()         -- 8.0
? Forma().area()              -- errore: 2: abstract function called
```

- `abstract` al posto del corpo (anche per `proc`, metodi generici e funzioni del modulo): la funzione
  ha solo la firma.
- La classe si può istanziare e una derivata ridefinisce il metodo come sempre. **Chiamare** il metodo
  astratto è l'errore a runtime `abstract function called`, sulla riga della dichiarazione.
- `pure abstract` dichiara un metodo astratto puro: le ridefinizioni devono essere `pure`.
- Le proprietà che le implementazioni di una classe astratta devono rispettare si scrivono come
  **leggi** (`law Pila.push_top(Pila p, int v) ...`) e si controllano con `test ListaPila for each
  [...]`: vedi `docs/leggi in cpl2.md`.

### 8.2 Attributi costanti: `const`

```
var int n := 0
func int prossimo()
  n := n + 1
  result := n
end
class Ordine
  const int numero := prossimo()
  var str stato := "nuovo"
end
? Ordine().numero, " ", Ordine().numero     -- 1 2
```

- `const T k := e` nel corpo della classe è un attributo come `var`: l'inizializzatore gira **per ogni
  istanza**, prima di `Init`, nell'ordine del testo con gli altri.
- Dopo la costruzione non si assegna più: `k := v` in un metodo (anche in `Init`) è l'errore di
  compilazione `'k' is a constant and cannot be assigned`; `o.k := v` e `this.k := v` sono l'errore a
  runtime `k: a constant cannot be assigned`.
- Il valore va dato nella dichiarazione (`constant 'k' needs a value`). `var T k := e const` è un
  sinonimo.
- Una derivata non può ridichiarare `k`, e un attributo costante non può stare dentro uno stato
  (sezione 9).
- Il valore è **congelato** con tutto ciò che contiene (il `const` è profondo, `docs/moduli in
  cpl2.md` sezione 2): `const array[int] tab := [1, 2]` e poi `tab.Append(3)` in un metodo è
  `Append: the value is constant and cannot be modified`.

**Un'istanza costante.** Un'istanza assegnata a una costante (`const Conto c := Conto()`) è congelata:
nessun suo attributo si scrive più, neanche dai suoi metodi.

```
class Conto
  var int saldo := 0
  proc Versa(int n)
    saldo := saldo + n
  end
end
const Conto c := Conto()
? c.saldo
c.Versa(10)
```

stampa `0` e si ferma con `m:4: saldo: the instance is constant and cannot be modified`. Le altre
istanze della classe non cambiano.

### 8.3 Membri locali: `local`

`local` dopo una lista di `var`/`const`, o dopo i parametri di un metodo, rende i nomi raggiungibili
**solo come nomi semplici**, mai con il punto:

```
class Conto
  var int saldo := 0 local
  proc deposita(int n)
    saldo := saldo + n          -- ammesso: nome semplice
  end
  func int controlla() local
    result := saldo
  end
end
var Conto c := Conto()
c.deposita(5)
? c.saldo                       -- errore: saldo is local to class m.Conto
```

- I metodi della classe e delle derivate li usano come nomi semplici (`saldo`, `controlla()`).
- `o.x`, `altro.x` (un'altra istanza della stessa classe), `C.x` sono l'errore a runtime `x is local
  to class m.C`. `this.x` su un nome che il compilatore sa locale è l'errore di compilazione `'x' is
  local: use the bare name`.
- `v.Dict` non li elenca; `inherited()` e `inherited.m()` raggiungono un metodo locale della base.
- Lo stesso `local` vale per i nomi di un modulo (`docs/moduli in cpl2.md`, sezione 2.5).

### 8.4 Metodi puri: `pure`

`pure` dopo i parametri (dove va `local`; si possono scrivere tutti e due) dichiara un metodo **puro**:

- nel corpo `this` si legge ma non si scrive: `this.x := ...` e `x := ...` su un attributo sono
  l'errore di compilazione `'x' cannot be assigned in a pure func`;
- una variabile del modulo non si legge (`'x' is a module variable: a pure func cannot read it`), una
  costante sì;
- le chiamate nel corpo devono andare a funzioni pure, altrimenti `f is not pure` a runtime.

Le condizioni dei contratti e degli stati possono chiamare solo funzioni pure. Le regole complete sono
in `docs/contratti in cpl2.md`, sezione 5.1.

---

## 9. Stati: `with` nel corpo della classe

Un blocco `with <condizione> [Nome] ... end` nel corpo di una classe dichiara uno **stato**: i metodi
e gli attributi scritti dentro valgono solo quando la condizione è vera. È un contratto: si controlla con `-c` o `--contracts`
(`docs/contratti in cpl2.md` 1).

```
class Conto
  var int saldo := 0
  with saldo > 0 Positivo
    proc preleva(int n)
      saldo := saldo - n
    end
  end
  proc deposita(int n)
    saldo := saldo + n
  end
end
var Conto k := Conto()
k.preleva(1)        -- errore: preleva: the instance is not in state m.Conto.Positivo
k.deposita(5)
k.preleva(2)
? k.saldo, " ", k.Positivo, " ", (k is Conto.Positivo)     -- 3 true true
```

- **La condizione** si scrive come il corpo di un metodo (vede gli attributi, `this`, i nomi del
  modulo) e può chiamare solo funzioni pure. Gli stati si annidano: uno stato interno vale solo dentro
  quello esterno.
- **Metodi nello stato:** all'ingresso si controlla che l'istanza sia nello stato (un `pre` implicito),
  comunque il metodo venga chiamato. Dentro il corpo l'istanza può uscire dallo stato: è una
  transizione.
- **Attributi nello stato:** si leggono sempre, ma si **scrivono** solo nello stato: `<attr>: the
  instance is not in state ...`. Non possono avere un inizializzatore, e `Init` non può stare in uno
  stato.
- **Il nome** dello stato è un membro costante: `k.Positivo` vale `true` o `false`, e `Conto.Positivo`
  è un **tipo** che contiene le istanze in quello stato in quel momento (`is`, `switch type`, `-c` sui
  parametri, vincoli dei generici).
- Uno stato senza nome dà messaggi come `... not in the with state of line 3 of m.Conto`.
- La freccia dei contratti si presta alle transizioni: `proc Chiudi() Aperto >> Chiuso`
  (`docs/contratti in cpl2.md`, sezione 3.3).

---

## 10. Invarianti: `invariant`

Nel corpo di una classe, fuori dai metodi, `invariant <cond> [: <msg>]` dichiara un predicato sullo
stato di un'istanza che deve valere **fra una chiamata e l'altra**. Si controlla con `-c` o `--contracts`:

```
class Conto
  var int saldo := 0
  invariant saldo >= 0 : "saldo negativo"
  proc versa(int n)
    saldo := saldo + n
  end
  proc preleva(int n)
    saldo := saldo - n
  end
  proc sposta(int n)
    saldo := saldo - n      -- per un tratto l'invariante e' falso
    mostra()                -- chiamata interna: nessun controllo
    saldo := saldo + n
  end
  proc mostra()
    ? "saldo ", saldo
  end
end

var Conto c := Conto()
c.versa(5)
c.sposta(10)
? c.saldo
c.preleva(8)
```

```
saldo -5
5
m:24: preleva: invariant: saldo negativo
```

- **Quando si controlla:** dopo la costruzione (dopo gli inizializzatori degli attributi e dopo
  `Init`); all'uscita normale di un metodo chiamato **dall'esterno** dell'istanza (dal modulo, da una
  func, da un metodo di un'altra istanza, anche attraverso un metodo preso come valore); dopo una
  scrittura esterna di un attributo (`c.saldo := -1` dà `saldo: the invariant of line 3 of m.Conto is
  false`, sulla riga della scrittura). Le chiamate interne (`mostra()`, `this.m()`, `inherited`) e le
  scritture di un metodo sulla propria istanza non controllano niente: dentro un metodo l'invariante
  può essere falso per un tratto. Un metodo uscito con un'eccezione non controlla.
- **I messaggi** nominano il metodo, la classe (costruzione) o l'attributo (scrittura): `<chi>: the
  invariant of line <n> of m.C is false`, oppure `<chi>: invariant: <msg>`; l'errore è sulla riga
  della chiamata, della costruzione o della scrittura. Una condizione che non è un bool è `invariant:
  the condition is not a bool: <valore>`.
- **La condizione** vede `this`, gli attributi, i metodi e i nomi del modulo come il corpo di un
  metodo, ed è un contesto puro: chiamare una funzione non `pure` è `f is not pure`.
- **Più invarianti** valgono tutti, in ordine di testo. Una derivata rispetta anche quelli delle basi
  (prima le basi, ogni classe una volta in un diamante) e non può toglierli.
- **Dentro un `with`** di classe non si può scrivere: `an invariant cannot be inside a with` (errore
  di compilazione).
- **Costo:** solo le classi con invarianti pagano i controlli; le altre non cambiano.
- **`verify`** controlla gli invarianti di una classe del modulo alla fine di ogni metodo non `local`,
  di `Init`, dopo `C()` e dopo una scrittura da fuori (l'obbligo `invariant of C`), e li assume
  all'ingresso dei metodi (`docs/verify in cpl2.md`, sezione 5.5).

---

## 11. Metodi in C++: `native auto`

`native auto` in fondo alla riga di una classe fa tradurre in C++ i suoi metodi; in fondo alla firma, un metodo solo:

```
class punto native auto
  var float x := 0.0
  func float doppio()
    result := x * 2
  end
end
```

`cpl2-comp --build geo.cpl` crea la libreria accanto a `geo.pcd`. Senza la libreria la classe funziona lo stesso, in cpl2.
Il segno non cambia che cosa fa la classe: attributi costanti, stati, invarianti e ridefinizioni valgono come sempre. Una
classe derivata ha bisogno del suo segno. Quando conviene è in
[`librerie native in cpl2.md`](<librerie native in cpl2.md>), sezione 16.

## 12. Cosa non c'è ancora

- **Invarianti di classe:** `verify` non li usa per le classi generiche e di altri moduli; un invariante non si controlla quando un attributo
  cambia attraverso un riferimento (`@x`) o un contenitore condiviso; nessun controllo che le
  ridefinizioni rispettino gli invarianti delle basi oltre al controllo a runtime.
- **Metodi astratti:** nessun controllo che una derivata li ridefinisca (l'errore arriva solo alla
  chiamata). Le leggi ci sono come test (`docs/leggi in cpl2.md`), non come controllo statico.
- **Antenati non diretti come qualificatori:** `X.m` con `X` antenato non diretto non c'è; si passa
  dalla base diretta che lo contiene. Non c'è nemmeno un modo di scegliere la base di `inherited`
  (`inherited(B1).p()`), né la chiamata qualificata degli accessori della base.
- **Contratti ereditati:** i `pre` non si ereditano (i `post` sì, `docs/contratti in cpl2.md` 8.1).
- **Delega:** `this` in un metodo inoltrato è sempre il delegato; niente delegato in un parametro valore o in una variabile di modulo; se
  la condizione di uno stato di `I` nomina un `local` di `I`, `c is I.Stato` con una `C <I>` che non delega si ferma con `name not
  found`.
- **`redef`** con un valore iniziale (`redef T x := e`).
- **Accesso statico alla classe:** è da vietare (`classi.cpl`). Oggi `Punto.x` vale `nil` e
  `Punto.m(...)` dà `calling unbound method`, tranne che nella chiamata qualificata della sezione 4.1.
- **Attributi costanti:** un valore assegnato in `Init` invece che nella dichiarazione; la
  ridefinizione in una derivata; la lettura dalla classe (`C.k` vale `nil`: si usa una `const` del
  modulo).
- **`local` e accessori:** un attributo locale con un `get_x` pubblico (sola lettura dall'esterno) è
  ancora `x is both a member and an accessor`.
- **Metodi puri:** la mutazione degli oggetti non è controllata (`a[i] :=`, `o.x :=` su un altro
  oggetto, `Append` su un parametro); le chiamate implicite (accessori, `Slice`, `Eq`, stati) in un
  contesto puro non sono controllate.
- **Uguaglianza:** `Eq` è chiamato solo con l'istanza a sinistra (`1 = p` non chiama `p.Eq(1)`); le
  istanze come chiavi di un dict usano ancora il `print()` (tutte le istanze di una classe finiscono
  sotto la stessa chiave); niente ordinamento (`<` fra istanze) né uguaglianza strutturale automatica.
- **Stati:** in `verify` gli stati delle classi generiche e di altri moduli (quelli del modulo ci
  sono: `state of C.m`, `state for x`), le transizioni dichiarate, il restringimento dopo `if f.Aperto`, i sottostati dichiarati da una derivata, una guardia sulla ricorsione (una
  condizione che chiama un metodo del proprio stato non termina).
- **Metodi speciali generici:** `Init`, `Slice`, `Storeslice`, `Multislice`, `Multistoreslice`, `Eq`, `Clone`, `Print`, `Done`, `Call` e gli accessori non
  possono essere generici.
- **Attributi per nome:** niente valore di ripiego per un nome che manca (si usa `try`), né `LoadAttr` su classi e moduli.
- **Rilascio:** `Done` non gira appena l'oggetto diventa irraggiungibile, ma alla raccolta successiva; non c'è un blocco che la chiami da solo
  all'uscita (si usa `try ... finally` con `o.Done()`).
- **Chiamata:** un `array[C]` non entra in un `array[(int: int)]`: solo la singola istanza vale come funzione.
- **Più indici:** niente intervalli (`a[1:3]`), indici negativi o riferimenti a un elemento (`@a[i,
  j]`); un'unione o un `T!` scritti dopo la virgola in un'espressione (`f[int, int|str]`) si passano da
  un alias `type`.
- **Copia:** solo profonda (niente copia superficiale); un `Clone` scritto nella classe non vede le
  copie già fatte dalla clonazione che lo chiama, quindi un valore che condivide con il resto non resta
  condiviso; `o.Clone()` scritto direttamente non controlla la classe del risultato (lo fa solo la copia
  profonda di un contenitore); `verify` tratta `Clone` come una chiamata qualunque.
