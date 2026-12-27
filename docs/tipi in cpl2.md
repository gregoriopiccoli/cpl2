# I tipi in cpl2

Questo manuale descrive i tipi di cpl2:

- i tipi base e i letterali;
- `nil` e i tipi che lo rifiutano;
- le unioni, i contenitori, le firme delle funzioni, le classi e le enum;
- gli alias e i tipi con predicato (`with`);
- quando e come i tipi vengono controllati;
- `is` e `switch type`.

Ogni esempio è stato eseguito con l'interprete: gli output e i messaggi riportati sono quelli reali.
Nei messaggi `m` sta per il nome del modulo.

---

## 1. L'idea in breve

- **Valori e variabili.** Ogni **valore** ha un tipo: un intero è un `int`, un'istanza ha la sua
  classe. Ogni **variabile** (anche un parametro, un risultato o un elemento di un contenitore
  tipato) ha un **tipo dichiarato**, obbligatorio: `var int x`, `var any y`.
- **Promozione.** Il tipo dichiarato **adatta sempre** il valore: un `int` assegnato a un `float`
  diventa un `float`, e un array aperto assegnato a un `array[int]` viene marcato.
- **Controllo.** Il tipo dichiarato **controlla** il valore solo con `--typecheck`, o con `-c` che controlla
  tutto (anche contratti e test): senza, un'assegnazione incompatibile passa. `runtest` usa sempre `-c`.
- **Operatori.** Controllano **sempre** i tipi dei loro operandi: `1 + "a"` è un errore con o senza
  `-c`.
- **`verify`.** Usa i tipi dichiarati per dimostrare che certi errori non possono capitare (vedi
  `docs/verify in cpl2.md`).

```
var int x := "a"
? x
-- senza -c:  a
-- con -c:    m:1: x: value a is not compatible with type int
```

---

## 2. I tipi base

| tipo | valori | letterali |
|---|---|---|
| `int` | interi con segno a 64 bit | `42`, `-7` |
| `float` | numeri in virgola mobile (`double`) | `3.14`, `2.0` (niente esponente: `1e3` non è un letterale) |
| `str` | stringhe UTF-8 | `"testo"`, `'testo'` |
| `bool` | `true`, `false` | `true`, `false` |
| `date` | date da 0000 a 9999 | `#2026-12-09#` (anche `#20261209#`, `#2026/12/09#`, `#2026.12.09#`) |
| `datetime` | data e ora al millisecondo | `#2026-12-09 10:30#`, `#2026-12-09T10:30:15.250#` |
| `clocktime` | ora del giorno | `#10:30#`, `#10:30:15#`, `#103015.250#` |
| `any` (o `?`) | qualunque valore, `nil` compreso; il `?` di una variabile lo sostituisce `elaborate` con il tipo del valore (`docs/elaborazione in cpl2.md` 3.2) | — |

```
var int i := 9223372036854775807
var float f := 1                  -- promosso: 1.0
var str s := "città"
var date d := #2026-12-09#
var datetime dt := #2026-12-09 10:30#
var clocktime ct := #10:30:15#
? i, " ", f, " ", s, " ", d, " ", dt, " ", ct
-- 9223372036854775807 1.0 città 2026-12-09 2026-12-09 10:30:00 10:30:15
```

Ci sono anche altri tipi predefiniti fuori da questa tabella: `error`, il tipo delle eccezioni (vedi
`catch`), `file.File` dal modulo nativo `file`, `socket.Socket` dal
modulo nativo `socket`, `ipc.Server` e `ipc.Proxy` dal modulo nativo `ipc`.

### 2.1 `int`

- È **l'unico tipo intero**: niente `long`, `byte` o senza segno. Va da
  `-9223372036854775808` a `9223372036854775807`.
- **Non trabocca:** `+ - *`, il meno unario e `div` che uscirebbero dall'intervallo sono
  l'errore a runtime `integer overflow`, mai un risultato sbagliato. Anche un `for` che arriva al
  massimo si ferma così.
- **Divisione fra interi:** `/` dà sempre un `float`, anche quando il risultato è un numero intero; `div` è la
  **divisione intera** (toglie i decimali) e `mod` il resto. Dividere per zero, con tutti e tre, è `integer division by zero`.
  Con un `float` `mod` dà il resto come `float`, con il segno del primo numero (`-7.5 mod 2` è `-1.5`; con divisore zero `nan`), `div` è un errore.
- `Max(...)` e `Min(...)` danno il maggiore e il minore di quanti valori si vuole, anche stringhe e date: `Max(3, 7, 5)`, `Min(a!)` per un
  array. Saltano i `nil`, e fra valori uguali resta il primo. `math.Max` e `math.Min` prendono due numeri, e il loro risultato è un numero.

  ```
  ? 7 / 2, " ", 6 / 2, " ", 7 div 2, " ", 7 mod 2     -- 3.5 3.0 3 1
  ```

  Quindi `var int m := (a + b) / 2` con `-c` è un errore di tipo: si scrive `(a + b) div 2`. `verify` trova questi punti
  senza eseguire il programma (`type of m`). Fino al 2026-12-25 `/` fra due `int` era la divisione intera: un `.pcd`
  compilato prima la fa ancora, un sorgente ricompilato no.

- **Letterali:** un letterale oltre il massimo è un errore di compilazione (`integer constant out of
  range`), con l'eccezione di `-9223372036854775808`.

### 2.2 `float` e la promozione

- **Operatori misti.** Fra un `int` e un `float` l'intero diventa un `float`: `2 * 1.5` vale `3.0` e
  `1 = 1.0` vale `true`. Oltre 2^53 la conversione arrotonda.
- **Divisione per zero.** Fra float segue IEEE: `inf`, `-inf`, `nan`.
- **Stampa.** Un float si stampa nella forma più corta che si rilegge uguale, sempre con il punto:
  `2.0`.
- **Promozione nelle assegnazioni.** Un `int` diventa `float` quando è assegnato a una variabile, a un
  parametro, a un risultato o a un elemento il cui tipo richiede un float. Succede **con e senza**
  `-c`:
  - `float`, `float!`;
  - un'unione che contiene `float` ma non accetta già l'intero: `var float|str x := 1` vale `1.0`,
    `var int|float x := 1` resta `1`.

  Il contrario non c'è: `var int i := 1.5` è un errore con `-c`.

### 2.3 `str`

- **UTF-8, contata in caratteri.** I metodi (`Len`, `Left`, `Substr`, `At`...) contano i **caratteri**,
  non i byte.
- **Niente sequenze di escape** nei letterali: un tab scritto è un tab, e per un a capo si usa `Chr(10)`.
- **Concatenazione** con `+`, solo fra stringhe: `"a" + 1` è `str + with a non str`.
- **Da un valore al suo testo** con `Str(v)`: è lo stesso testo che stampa `?`, per ogni valore, `nil` compreso.

  ```
  ? "n = " + Str(5) + ", " + Str([1, "a"]) + ", " + Str(nil)     -- n = 5, [1,a], nil
  ```

  Lo stesso testo lo dà il metodo **`v.Print()`**, che ha ogni valore, anche una func, una classe o un modulo: `(5).Print() + "!"` è `5!`. Non
  stampa niente. Su `nil` è un errore, come ogni metodo; se un modulo o una classe dichiara un suo `Print` vale quello, e il testo si ha con
  `Str`. Una classe decide così come si stampano le sue istanze (`docs/classi in cpl2.md` 1.5).
- **Da un testo al numero** con `IntVal(s)`, `FloatVal(s)` e `Val(s)`, che dà un `int` o un `float` secondo il testo. Il testo
  deve essere tutto un numero, a parte gli spazi intorno; altrimenti il risultato è `nil`, senza errori, o il secondo argomento. Il
  separatore dei decimali è il punto.

  ```
  ? IntVal(" 12 ") + 1, " ", FloatVal("2.5"), " ", Val("1e3")     -- 13 2.5 1000.0
  ? IntVal("12abc"), " ", FloatVal("3,5"), " ", IntVal("abc", 0)  -- nil nil 0
  ```

- **Confronti** `< <= > >=` byte per byte.

### 2.4 Date e ore

- **Confronti.** `date`, `datetime` e `clocktime` si confrontano con `= <> < <= > >=` in ordine
  cronologico. Una `date` contro un `datetime` conta come la sua mezzanotte.
- **Niente aritmetica:** `#2026-01-01# + 1` è un errore. Si usano i metodi `AddDays`, `AddMonths`,
  `DaysTo`, `Format`...
- **Niente promozione** fra loro: `d.WithTime(t)` costruisce il `datetime`.

### 2.5 `bool`

Le condizioni (`if`, `while`, `and`, `or`, `not`, `assert`, ...) vogliono un `bool`: un altro valore è
l'errore `the condition is not a bool: <v>`. Non esiste conversione implicita da numeri o stringhe.

---

## 3. `nil` e i tipi `T!`

`nil` è "nessun valore". Una variabile dichiarata senza valore vale `nil`, e così un parametro non
passato senza default.

- **Ogni tipo ammette `nil`** in assegnazione: `var int x := nil` va bene anche con `-c`.
- **`T!` rifiuta `nil`** (si scrive anche `T not`):

  ```
  var int! x := nil
  -- con -c: m:1: x: value nil is not compatible with type int!
  ```

  Si annida (`array[str!]`, `tuple[int!, str]`) e vale anche per `any!`, cioè qualunque valore ma non
  `nil`. Un tipo che rifiuta `nil` si **stampa** sempre come `T!`.
- **`is` è più severo.** `nil` appartiene **solo** ad `any` (o a un'unione che contiene `any`), quindi
  `(nil is int)` è `false` anche se `var int x := nil` è accettato. Vedi sezione 10.
- **`=` e `<>` con `nil` a destra** funzionano con qualunque valore: `x = nil`, `x <> nil`.

Una variabile `T!` si può dichiarare senza valore, ma **va assegnata prima di leggerla**. Con `-c` la lettura è un errore,
anche se è solo un confronto (`i = nil`):

```
var int! i
? i                 -- con -c: m:2: i: used before being assigned
i := 1
? i                 -- 1
```

Passare `@i` a una proc che lo riempie non è una lettura. Gli attributi `T!` devono avere un valore alla fine della costruzione
(`docs/classi in cpl2.md`, sezione 1.2). Senza `-c` non si controlla niente, come per gli altri tipi.

### 3.1 `var default`: partire dal valore vuoto

`var default T a, b` dichiara variabili che partono dal **valore vuoto** del tipo invece che da `nil`:

| tipo | valore |
|---|---|
| `int`, `float`, `bool`, `str` | `0`, `0.0`, `false`, `""` |
| `array[...]`, `dict[...]` | `[]`, `{}`, nuovi ogni volta che si esegue la dichiarazione |
| `date`, `datetime`, `clocktime` | `2001-01-01`, `2001-01-01 00:00:00`, `00:00:00` (come in `cpl`) |

```
var default int i, j
var default str! s
var default array[int] a
a.Append(i)
? i, " ", j, " [", s, "] ", a      -- 0 0 [] [0]
```

- Vale anche per `T!`, per un alias e per un tipo con `with` (il valore è quello del tipo base, e con `-c` il predicato lo controlla).
- Gli altri tipi (`any`, classi, enum, unioni, tuple, firme) non hanno un valore vuoto: `var default punto p` è l'errore
  `p: type m.punto has no default value`. Per un oggetto si scrive `var punto p := punto()`.
- Non si dà un valore (`a default variable cannot have a value`) e non si aggiunge `const`.
- `default` non è una parola riservata: `var int default := 3` resta valido.
- In una classe serve anche al salvataggio: `docs/moduli in cpl2.md`, sezione 4.2.

### 3.2 Quando usare `T!`

`T!` è il modo di dire **obbligatorio**, per i parametri, e aiuta molto `verify`: un `int!` non
richiede di dimostrare "non è `nil`" a ogni operazione.

---

## 4. Unioni: `T1|T2`

```
var int|str u := 5
u := "cinque"          -- ammesso
? (5 is int|str), " ", (5.0 is int|str)     -- true false
```

Un valore appartiene all'unione se appartiene a una delle alternative. Le operazioni su un valore di
tipo unione non sono controllate dal compilatore: `u + 1` fallisce a runtime se `u` è una stringa. Per
trattare i casi si usa `switch type` (sezione 10.2).

---

## 5. Contenitori

| tipo | letterale | note |
|---|---|---|
| `array[T]` | `[1, 2, 3]` | indici da 0, `a[i]`, `a.Len`, `Append`, `Insert`, `Remove`, `Sort()`, `Clone()` |
| `dict[T]` | `{"a": 1, "b": 2}` | chiavi **sempre stringhe** (la chiave è `print()` del valore usato), `d[k]`, `Keys()`, `Has()`, `Clone()`... |
| `tuple[T1, T2, ...]` | `\|1, "uno"\|` | lunghezza fissa, `t[i]`, tipo per posizione, `Clone()` |

`T` è il tipo degli elementi (dei valori per un dict). `array[any]` / `dict[any]` accettano tutto.

Un contenitore si passa per riferimento: `var any b := a` e un parametro vedono lo stesso array.
`Clone()` ne fa una **copia profonda**: i contenitori contenuti sono copiati a loro volta, le istanze
clonate (`docs/classi in cpl2.md` sezione 1.5), numeri, stringhe, date, funzioni e classi condivisi.
Un valore che compare due volte si copia una volta sola (e un array che contiene se stesso dà una copia
che contiene se stessa), la copia ha lo stesso marchio dell'originale (sezione 5.1) e non è mai
congelata, anche se l'originale è una costante:

```
var array[any] a := [1, [2, 3]]
var array[any] b := a.Clone()
b[1].Append(4)
? a, " ", b                   -- [1,[2,3]] [1,[2,3,4]]
var array[int] x := [1]
var array[any] s := [x, x].Clone()
s[0].Append(2)
? s[1], " ", x                -- [1,2] [1]
```

**Più indici.** `a[i, j, k]` è la catena `a[i][j][k]`, anche fra array, dict e tuple mescolati, e
`a[i, j, k] := v` è `a[i][j][k] := v`: errori, promozione, controllo di tipo e `const` sono quelli di
ogni passo e dell'ultimo contenitore. Gli indici sono espressioni qualunque, valutate una volta da
sinistra a destra. Una classe definisce il proprio significato con `Multislice`/`Multistoreslice`
(`docs/classi in cpl2.md` sezione 1.5).

```
var array[any] a := [[0, 0], [0, 0]]
var array[any] b := [[1, 2], [3, 4]]
a[1, 0] := b[0, 1]
? a                           -- [[0,0],[2,0]]
var dict[any] d := {"r": [1, 2]}
d["r", 1] := 9
? d["r"], " ", d["r", 0]      -- [1,9] 1
```

**Ordinare: `Sort`.** `a.Sort()` ordina l'array **sul posto**, secondo `<`, e restituisce l'array stesso: non una copia
(per quella `a.Clone().Sort()`). I `nil` vanno all'inizio, i `nan` alla fine; elementi uguali restano nell'ordine di partenza.
Valori che `<` non confronta danno il suo errore, e l'array resta com'era.

Per un altro ordine si passa una **funzione di confronto**, che torna `-1` se il primo valore viene prima, `0` se sono uguali, `1`
se viene dopo. Deve dichiarare di esserlo, con `<Compare[T]>`:

```cpl2
? ["pera", nil, "mela"].Sort()
class Persona
  var str! nome := ""
  var int! eta := 0
  proc Init(str! n, int! e)
    nome := n
    eta := e
  end
  func str Print() pure
    result := nome
  end
end
func int! perEta(Persona! a, Persona! b) <Compare[Persona!]> pure
  result := iif(a.eta < b.eta, -1, iif(a.eta > b.eta, 1, 0))
end
test perEta for each [Persona("x", 1), Persona("y", 2), Persona("z", 2)]
var array[Persona!] p := [Persona("Ada", 36), Persona("Bo", 20), Persona("Cy", 36)]
? p.Sort(perEta)
```
```output
[nil,mela,pera]
[Bo,Ada,Cy]
```

- `Compare` è un nome predefinito, come se ogni modulo avesse `func [T] int! Compare(T a, T b) pure abstract`: la funzione è quindi
  `pure` e il risultato `int!`. Le sue leggi dicono che cosa è un confronto, e `test perEta for each [...]` le prova
  (`docs/leggi in cpl2.md` sezione 3.3).
- Una funzione che non lo dichiara è un errore, con ogni opzione: `Sort: order: value ... is not compatible with type
  Compare[int]`. Un `<Compare[Persona]>` ordina anche un `array[Studente]`, se `Studente` deriva da `Persona`.
- Con una funzione anche i `nil` li confronta lei. Se l'array può contenerne, il tipo è `Compare[Persona]` e la funzione li considera.
- Un valore diverso da `-1`, `0`, `1` è `Sort: the comparison gave 5, expected -1, 0 or 1`: `result := a - b` non va bene. Dopo un
  errore l'array è quello di prima.

### 5.1 Aperti e marcati

Un contenitore è **aperto** o **marcato**:

- **Aperto.** Un letterale (`[1, 2]`) o una comprehension produce un contenitore aperto, che non ha un
  tipo proprio: accetta qualunque elemento.
- **Marcato.** Quando un contenitore aperto è assegnato a una variabile, a un parametro o a un
  risultato di tipo contenitore, viene **marcato** con quel tipo **per sempre**. Il marchio sta
  **nell'oggetto**, non nella variabile. Succede con e senza `-c`, e gli elementi vengono adattati:

  ```
  var array[float] af := [1, 2]
  ? af                         -- [1.0,2.0]
  ```

- **Scritture in un contenitore marcato.** `a[i] :=`, `Append`, `Insert`, `d[k] :=` adattano il valore
  e, con `-c`, lo controllano con il tipo **dell'oggetto**. Questo vale anche quando l'oggetto si
  raggiunge da una variabile più generica:

  ```
  var array[int] a := [1]
  var array[any] b := a        -- stesso oggetto, marcato array[int]
  b.Append("z")
  -- con -c: m:3: array[int]: value z is not compatible with type int
  ```

  Per questo un `array[int]` può stare dove serve un `array[any]` (covarianza) senza rischi: il
  contenitore difende comunque il suo tipo.
- **Tuple.** Non si marcano mai: si controllano posizione per posizione.

### 5.2 Costruttori tipati

`array[int](1, 2, 3)`, `array[str]()`, `dict[int]("a": 1, "b": 2)`, `dict[int]()` creano un contenitore
**già marcato**. Gli argomenti sono sempre elementi, mai un contenitore da copiare.

```
? array[int](1, 2, 3), " ", dict[str]("a": "x")      -- [1,2,3] {a:x}
```

### 5.3 `is` sui contenitori

- **Marcato:** si giudica dal suo tipo.
- **Aperto:** si controlla elemento per elemento (per un dict i valori, non le chiavi).

```
? ([1, 2] is array[int]), " ", ([1, "a"] is array[int])     -- true false
var array[any] aa := [1]
? (aa is array[int])          -- false: e' marcato array[any]
```

### 5.4 `generator[T]`

È il tipo del valore che dà la chiamata di un generatore (`docs/generatori in cpl2.md`): `var generator[int] g := pari()`. Il tipo degli elementi è
quello della firma della func; `is` lo confronta senza eseguire il corpo.

---

## 6. Funzioni come valori: le firme

Una `proc` o una `func` è un valore, con un tipo che è la sua **firma**:

| firma | significato |
|---|---|
| `(int, str)` | una `proc` con due parametri `int` e `str` |
| `(str: int)` | una `func` che riceve un `int` e ritorna una `str` (il risultato va **prima** di `:`) |
| `(int:)` | una `func` senza parametri che ritorna un `int` |
| `(int: int n)` | il parametro in quella posizione si deve chiamare `n` |
| `()` | una `proc` senza parametri |

```
func int doppio(int n)
  result := n * 2
end
var (int: int) g := doppio
? (doppio is (int: int)), " ", (doppio is (str: int)), " ", (doppio is (int))
-- true false true
```

Una firma accetta una funzione se:

- **Ruolo:** una `func` va dove si aspetta una `proc` (il risultato si ignora), il contrario no;
- **Parametri:** la funzione ha almeno i parametri della firma, e quelli in più hanno un default;
- **Tipi:** i parametri sono **controvarianti** (la funzione accetta almeno quello che la firma
  promette di passare), il risultato **covariante**;
- **Nomi:** quelli scritti nella firma devono coincidere.

Anche un'istanza di una classe con il metodo speciale `Call` va dove si aspetta una firma, se `Call` la rispetta (`docs/classi in cpl2.md` 1.5).

Valgono anche per i metodi legati (`o.m`) e i built-in. Le regole dei parametri sono in
`docs/parametri in cpl2.md`.

### 6.1 Funzioni generiche

Il manuale completo dei generici è `docs/generici in cpl2.md`.

Una `func` o una `proc` del modulo può avere **parametri di tipo**, scritti fra `[` e `]` dopo
`func`/`proc`. Da sola è un **template**; con gli argomenti di tipo, scritti o inferiti dai valori
(più sotto), diventa una funzione vera:

```
func [T] T primo(array[T] a)
  result := a[0]
end
? primo                                -- <generic func m.primo[T]>
? primo[int]([7, 8])                   -- 7
? primo[str]                           -- <func str m.primo[str](array[str] a) -- pcode>
var (int: array[int]) g := primo[int]
```

- **La firma usa gli argomenti:** in `primo[int]` il parametro è un `array[int]` e il risultato un
  `int`, con la promozione e, con `-c`, il controllo di tipo.
- **`T` nel corpo** vale l'argomento (`var T x`, `(v is T)`), anche se il modulo ha un nome `T`; non
  si può assegnare né ridichiarare.
- **Ricorsione:** nel corpo il nome della funzione è la stessa istanziazione, `primo(...)` chiama
  `primo[int]`.
- **Cache:** argomenti uguali (anche un alias dello stesso tipo) danno la stessa funzione.
- **Vincoli:** `func [T<ordinabile>]` accetta solo argomenti di tipo che sono sottotipi di
  `ordinabile` (sezione 12): `ordinabile`, le classi che ne derivano o che vi sono conformi. Il
  dettaglio per ogni genere di tipo è in `docs/generici in cpl2.md`, sezione 7.1.
- **Argomenti:** come per le classi generiche, un'unione o un `T!` si passano attraverso un alias
  `type`.

In un ciclo conviene assegnare l'istanziazione a una variabile, perché ogni `primo[int]` scritto
cerca nella cache. Anche i metodi possono essere generici (`docs/classi in cpl2.md`, sezione 7.4).

**Inferenza.** Senza argomenti di tipo, la chiamata li deduce dai valori degli argomenti, a runtime,
e poi è la stessa chiamata con gli argomenti scritti:

```
? primo([7, 8])                        -- 7: T = int, dagli elementi
func [T] T max(T a, T b)
  if a > b
    result := a
  else
    result := b
  end
end
? max(1, 2.5)                          -- 2.5: int e float danno float
```

- **Il tipo di un valore:** `int`, `str`, la classe di un'istanza, il marchio di un array marcato;
  un array aperto passato a un parametro `T` dà `array[any]`, a un parametro `array[T]` dà il tipo
  dei suoi elementi.
- **La struttura:** `array[T]`, `dict[T]` (i valori), `tuple[T, U]`, `T!`, `pila[T]` (da
  un'istanza di `pila[int]` o di una sua derivata), i variadici `T a ...` e `T d*`, `@v` (il tipo
  dichiarato della variabile). Unioni, firme e `with` non danno informazione.
- **Niente informazione:** `nil`, un array vuoto, un parametro non passato. Un parametro di tipo
  senza informazione è un errore: `cannot infer T of func m.crea: give its type arguments`.
- **Conflitti:** i tipi dedotti per lo stesso parametro devono coincidere (tranne `int` con
  `float`), altrimenti `cannot infer T of func m.max: int and str`. Due classi diverse sono un
  conflitto anche se una deriva dall'altra: si scrive `max[forma](a, b)`.
- **Tutto o niente:** o si scrivono tutti gli argomenti di tipo o li si deduce tutti.

Una chiamata inferita costa circa il doppio di una con gli argomenti scritti; in un ciclo stretto
conviene assegnare l'istanziazione a una variabile. Il costruttore di una classe generica non
inferisce: `pila()` resta un errore.

---

## 7. Classi ed enum come tipi

- **Classi.** Una classe è un tipo. Un'istanza appartiene:
  - alla sua classe;
  - alle classi da cui deriva, anche indirettamente;
  - a quelle di cui dichiara la conformità (`<I>`), regola ereditata dalle derivate.

  ```
  class Forma
  end
  class Quadrato(Forma)
  end
  var Forma fq := Quadrato()
  ? fq, " ", Forma           -- <instance of m.Quadrato> <class m.Forma>
  ```

  Le classi sono tipi **nominali**: due classi con gli stessi membri restano diverse. Vedi
  `docs/classi in cpl2.md`.
- **Classi generiche.** `class [T] pila` è un template; `pila[int]` è una classe vera, usabile come
  ogni altra: `var pila[int] p`, `array[pila[str]]`, `(p is pila[int])`. Istanziazioni con argomenti
  uguali sono la stessa classe; `pila[int]` non sta in `pila[any]`. Fra i parametri possono esserci
  anche **valori** (`class [T, int dim] vector`): `vector[int, 3]` e `vector[int, 4]` sono classi
  diverse. Vedi `docs/generici in cpl2.md`.
- **Stati.** Lo stato con nome di una classe (`with saldo > 0 Positivo` nel corpo) è un tipo:
  `Conto.Positivo` contiene le istanze di `Conto` (o di una derivata) che in quel momento sono nello
  stato. Si usa con `is`, `switch type`, nei parametri con `-c` e come vincolo di un generico. Vedi
  `docs/classi in cpl2.md`, sezione 9.
- **Enum.** `enum colore rosso, verde` crea un tipo con i suoi valori, `colore.rosso`. Un valore di
  enum appartiene solo alla sua enum. Si confronta solo con `=`/`<>` (per identità); `<` e gli altri
  confronti sono un errore.
- **Uguaglianza fra istanze.** `a = b` con un'istanza a sinistra chiama il metodo speciale `Eq` della
  classe, se c'è, altrimenti è l'identità (mai un errore). Vedi `docs/classi in cpl2.md`, sezione 1.5.

---

## 8. Alias: `type`

`type <tipo> <nome>` dà un nome a un tipo, a livello di modulo:

```
type array[str] nomi
type int|str numero_o_testo
var nomi n := ["a"]
? nomi                         -- array[str]
```

- **Trasparente.** È un alias, non un tipo nuovo: `nomi` è indistinguibile da `array[str]` (si stampa
  così, `is` e `-c` usano il tipo sottostante). Tipi distinti (`type ... new`) non ci sono.
- **Dove.** Solo al livello del modulo, non nelle classi né nelle funzioni. Il nome è una costante.
- **Da un altro modulo:** `q.nomi` dopo `import q`.

---

## 9. Tipi con predicato: `with`

```
type int with this > 0 positivo
type int! with this > 0 positivo_obbligatorio
type int not with this > 0 positivo2         -- uguale al precedente
? (5 is positivo), " ", (-1 is positivo)     -- true false
```

Un tipo `with` è un tipo base più un **predicato** su `this`, il valore da controllare. Il predicato
si scrive anche direttamente nella dichiarazione: `var int with this < 0 negativo`.

- **Ordine dei controlli.** Prima la base, poi il predicato, solo se la base accetta.
- **Quando gira il predicato:**
  - nelle **assegnazioni** solo con `-c`:

    ```
    var positivo p := -3
    -- con -c: m:2: p: value -3 is not compatible with type int with(...)
    ```

  - con **`is` e `switch type`** gira **sempre**, anche senza `-c`;
  - la **promozione** non lo esegue mai: guarda solo la base, e il predicato vede il valore già
    promosso.
- **Cosa vede.** Il predicato vede `this` (che non si può assegnare) e i nomi del modulo che lo
  dichiara, non le variabili locali di chi lo usa. Deve valere un `bool`, altrimenti `with: the
  predicate is not a bool`.
- **`nil`.** Con una base che ammette `nil` il predicato gira con `this = nil`; una base `T!` rifiuta
  `nil` prima del predicato.
- **Stampa.** Un tipo `with` si stampa `int with(...)`: il testo del predicato non è nel p-code.

La descrizione completa, con unioni, contenitori, classi, generici e `verify`, è in `docs/tipi con
with.md`.

---

## 10. `is` e `switch type`

### 10.1 `is`

`(e is T)` o `is(e, T)` vale `true` se il valore di `e` appartiene al tipo `T`.

```
? (1 is int), " ", (1 is float), " ", (nil is int), " ", (nil is any)
-- true false false true
```

Le regole di `is` sono **più severe** di quelle dell'assegnazione:

- **`nil`.** Appartiene solo ad `any`.
- **Nessuna promozione.** `(1 is float)` è `false`.
- **Contenitori.** Gli aperti si controllano elemento per elemento, i marcati dal loro tipo.
- **Predicati.** Un tipo `with` esegue sempre il predicato.
- **Classi.** Contano la derivazione e la conformità.
- **Errore.** Un operando che non è un tipo è l'errore `is: 3 is not a type`.

### 10.2 `switch type`

Sceglie un ramo secondo il tipo del valore, con le regole di `is`; vince il primo `case` che combacia:

```
proc descrivi(int|str|array[int] v)
  switch type v
  case int
    ? "intero ", v + 1
  case str
    ? "stringa ", v.Upper()
  case nil
    ? "niente"
  else
    ? "altro ", v
  end
end
descrivi(1)          -- intero 2
descrivi("ciao")     -- stringa CIAO
descrivi(nil)        -- niente
descrivi([1, 2])     -- altro [1,2]
```

- Un `case` può elencare più tipi.
- `case nil` è il caso del valore mancante.
- Nel ramo la variabile resta del suo tipo dichiarato. Il restringimento automatico (`case int i`) non
  c'è ancora.

---

## 11. Quando i tipi sono controllati

| dove | senza `-c` | con `-c` |
|---|---|---|
| `var T x := e`, `x := e` | si adatta (promozione, marchio) | si adatta e si controlla |
| parametri, `result :=` | si adatta | si adatta e si controlla |
| `result` mai assegnato, alla fine di una func | niente (`nil`) | si controlla come `result := nil` |
| `result`, alla fine di una func | niente | si controlla di nuovo, se il tipo può smettere di valere (stato, `with`, contenitore, ...) |
| lettura di una variabile o di un attributo `T!` mai assegnato | niente (`nil`) | errore `x: used before being assigned` |
| attributi `T!` alla fine della costruzione e di `Retrieve` | niente | devono avere un valore |
| elementi di un contenitore marcato | si adatta | si adatta e si controlla |
| predicato di un tipo `with` in un'assegnazione | non gira | gira |
| parametri dei **built-in** | si adatta e si controlla **sempre** | uguale |
| parametri **per riferimento** (`T@`) | tipi **uguali**, sempre | uguale |
| operatori (`+`, `<`, `and`, ...) | controllano sempre gli operandi | uguale |
| condizioni (`if`, `while`, ...) | devono essere `bool`, sempre | uguale |
| `is`, `switch type`, `catch (T e)` | regole di `is`, sempre | uguale |

Una func che arriva in fondo al corpo senza aver assegnato `result` restituisce `nil`. Con `-c`, se il
tipo del risultato non accetta `nil`, è un errore sulla riga dell'`end`:

```
func int! primo(array[int] a)
  if a.Len > 0
    result := a[0]
  end
end
? primo([4, 5])
? primo([])
```

Senza `-c` stampa `4` e `nil`; con `-c` stampa `4` e si ferma con `m:5: result: value nil is not
compatible with type int!`. Un'uscita per eccezione non si controlla, e un tipo che accetta `nil`
(`func int`) non dà errore.

Il controllo si può leggere e cambiare dal programma con il built-in `typecheck()` (senza argomento:
lo stato attuale; `typecheck(true)`: lo accende e ritorna lo stato precedente).

### 11.1 Gli errori degli operatori

```
? 1 + "a"                  -- integer + with a non integer
? "a" + 1                  -- str + with a non str
? 1 = "1"                  -- int op = with a non int
? 1 = nil                  -- false   (nil a destra: sempre ammesso)
? true + 1                 -- plus not implemented
? 1 and true               -- and with a non boolean expression
? [1] = [1]                -- eq not implemented
? 9223372036854775807 + 1  -- integer overflow
```

Gli array e i dict non si confrontano con `=` (solo con `nil`).

---

## 12. Sottotipi

Fra tipi dichiarati (parametri di una firma, contenitori, alias, argomenti di tipo rispetto ai vincoli
dei generici) vale `S <= T` ("ogni valore di `S` sta in `T`"):

- **`any`.** Ogni tipo sta in `any`; `any` sta solo in `any`.
- **Tipi di base.** Solo nello stesso tipo: `int` non sta in `float` (la promozione vale per i
  valori, non fra tipi).
- **Unioni.** `S1|S2 <= T` se entrambe le alternative stanno in `T`; `S <= T1|T2` se `S` sta in una
  delle due.
- **`!`.** `S <= T!` solo se anche `S` esclude `nil`: `str` non sta in `str!`.
- **Contenitori.** `array[S] <= array[T]` e `dict[S] <= dict[T]` se `S <= T` (covarianti); le tuple
  posizione per posizione.
- **Generatori.** `generator[S] <= generator[T]` se `S <= T`.
- **Classi.** Una classe derivata, o conforme con `<I>`, sta nella base.
- **Firme.** Le regole della sezione 6.
- **`with`.** `S with ... <= T` se `S <= T` (il predicato restringe soltanto); `S <= T with ...` solo se
  sono lo stesso tipo: due predicati non si confrontano.

---

## 13. Come si stampano i tipi

- `any` si stampa `any`, anche se scritto `?`; un alias di `any` stampato da solo vale `nil`.
- Un tipo che rifiuta `nil` si stampa `T!`, anche se scritto `T not`: `int!`, `array[str!]`, `int!
  with(...)`.
- Le firme dei valori si stampano senza i nomi dei parametri: `(any:int, any)`. Le funzioni si stampano
  con i nomi: `<func int m.doppio(int n) -- pcode>`.
- Le classi si stampano `<class m.Forma>`, i messaggi di tipo usano la stessa forma lunga.
- Nei nomi delle istanziazioni e nei messaggi dei generici una classe si scrive `m.Forma`, anche
  dentro un tipo composto: `<class m.pila[array[m.punto]]>`, `m.numero|m.altro does not satisfy the
  constraint m.ordinabile of T`.

---

## 14. Cosa non c'è ancora

- **Inferenza:** non c'è per il costruttore delle classi generiche, né dal tipo atteso del
  risultato (`var int x := crea()`).
- **Restringimento nei rami:** in `switch type` (`case int i`) non c'è, e nemmeno dopo `if (x is
  int)` o `if c.Stato`.
- **Tipi distinti** (nominali, `type ... new`) e **alias con parametri** non ci sono: un alias è
  sempre trasparente, e si dichiara solo al livello del modulo.
- **Varianza** delle classi generiche: `pila[int]` non sta in `pila[any]`.
- **`switch type`:** mancano i controlli di completezza e dei `case` irraggiungibili.
- **Aritmetica con le date:** non c'è (solo i metodi `Add...`/`...To`); manca anche la lettura da
  stringa (`ParseDate`) e `time.Now()`.
- **Firme:** `...`, `*`, `@` e `pure` non si possono scrivere in una firma, e non c'è il sottotipo fra
  funzioni variadiche.
- **Tipi `with`:** nessuna guardia sulla ricorsione; il predicato non vede le variabili locali di chi
  lo usa.
- **`verify`:** conosce i valori solo di `int` e `bool`; degli altri tipi controlla il genere o la
  classe (`type of x`), ma non i valori. Unioni, alias, enum e tipi `with` del modulo li conosce; restano
  sconosciuti le firme e i tipi `with` dentro unioni e contenitori.
