# cpl2 per LLM: sintassi ed esempi

Questo documento serve a un modello linguistico che deve scrivere codice cpl2. Contiene tutto il necessario per
programmi normali; i manuali completi sono in `docs/<argomento> in cpl2.md`.

cpl2 somiglia a Pascal, Lua e Python ma **non è nessuno dei tre**. Se una costruzione non è descritta qui, non darla
per scontata: probabilmente non esiste.

Ogni blocco `cpl2` è un programma completo, eseguito con `./cpl2 -c`; il blocco `output` che lo segue è la sua
uscita reale.

## 1. Le regole da non sbagliare

1. **Assegnare è `:=`**. `=` è il confronto. Non esistono `==`, `!=`, `+=`, `++`. Diverso è `<>`.
2. **Ogni dichiarazione ha un tipo**: `var int x := 1`. Mai `var x := 1`. Se il tipo non importa: `var any x := 1`. (`var ? x := 1` vale lo stesso finché `cpl2-elaborate --types` non mette il tipo del valore: tu scrivi il tipo.)
3. **Non esistono `return`, `break`, `continue`** e non esisteranno. Il risultato si assegna a `result`, e la func
   prosegue fino al suo `end`. Un ciclo finisce quando la sua condizione è falsa.
4. **I blocchi finiscono con `end`** (`repeat` con `until`). Niente graffe, niente `then`, niente `do`, niente `:` a fine
   riga. L'indentazione non conta.
5. **Un'istruzione per riga.** L'a capo chiude l'istruzione, tranne dentro `(`, `[`, `{` o dopo un `\` in fondo alla riga.
6. **Si stampa con `?`**: `? "x = ", x`. I valori escono attaccati, senza spazi, con un a capo alla fine. Sono calcolati tutti
   prima di stampare: non mettere nella stessa `?` un array e una chiamata che lo modifica. **`??` stampa senza andare a
   capo**: `?? i, " "` in un ciclo, poi `? ""` per chiudere la riga.
7. **`func` ha un risultato, `proc` no.** Il tipo del risultato sta prima del nome: `func int doppio(int n)`.
8. **Si chiama sempre con le parentesi**: `p()`. La riga `p` da sola non chiama niente e non dà errore.
9. **Nessuna conversione implicita in stringa**: `"a" + 1` è un errore. Si scrive `"a" + Str(1)`.
10. **`Len` è senza parentesi**: `a.Len`. Gli altri metodi le vogliono: `s.Upper()`.
11. **Gli indici partono da 0**, non possono essere negativi, e scrivere oltre la fine è un errore: si usa `Append`.
12. **`not` lega più di tutto**: si scrive `not (a = b)`, mai `not a = b`.
13. **`is` vuole le parentesi**: `(x is int)`.
14. **`if`, `while`, `and`, `or`, `not` vogliono un `bool`**: `if a.Len > 0`, non `if a.Len`; `if x <> nil`, non `if x`.
15. **func, proc, classi, enum, `type` e `import` si scrivono solo a livello di modulo.** Niente funzioni annidate, niente
    lambda, niente chiusure.

## 2. Compilare ed eseguire

```sh
./cpl2-comp prog.cpl     # scrive prog.pcd; gli errori vanno su stderr
./cpl2 -c prog.pcd       # -c controlla tipi, contratti e test: usalo sempre
./cpl2 -c --jit prog     # compila da solo il programma e i moduli importati
./cpl2 prog              # senza opzioni non controlla niente: un assert falso passa
./cpl2 -c prog a.txt -v  # quello che segue prog sono i suoi argomenti (import param)
./cpl2-verify prog.pcd   # cerca di dimostrare i contratti (serve z3)
```

- Un modulo con il C++ scritto a mano nomina le librerie da collegare con `native link "sqlite3"`, a livello di modulo.
- Per far tradurre i corpi in C++ si scrive `native auto` in fondo alla firma di una func o alla riga di una classe, o
  `module native auto` come prima istruzione del file, e si compila con `./cpl2-comp --build geo.cpl` (crea `geo.so`). Il
  risultato non cambia: usalo solo se chi chiede il programma vuole più velocità.
- Il file sorgente ha estensione `.cpl`. Il programma è il codice a livello di modulo: non c'è un `main`.
- **Il compilatore controlla la sintassi, non i nomi né i tipi.** Un nome sbagliato o un argomento del tipo sbagliato
  sono errori a runtime, `modulo:riga: messaggio`. Compilare senza errori non basta: esegui il programma, facendolo
  passare da tutti i rami.
- Un errore non preso ferma il programma con codice 1.

## 3. Lessico

- **Commenti**: `--` oppure `//`, fino a fine riga.
- **Maiuscole e minuscole contano.** Le parole riservate sono minuscole, i metodi predefiniti iniziano con la maiuscola.
- **`;`** separa due istruzioni sulla stessa riga; di solito non si usa.
- **`\` in fondo a una riga** unisce la riga alla successiva; dopo possono esserci solo spazi e un commento. Una riga vuota o
  di solo commento dopo il `\` chiude l'istruzione. Dentro le parentesi non serve, e in una stringa è un carattere come gli altri.
- **Stringhe**: `"testo"` o `'testo'`, su una riga sola. **Non ci sono sequenze di escape**: `"\n"` sono due caratteri. Un
  a capo è `Chr(10)`; una virgoletta doppia si scrive fra apici, `'"'`.
- **Numeri**: `42`, `1_000_000`, `3.14`. Non `.5` né `1e3`.
- **Date**: `#2026-12-24#`, `#2026-12-24 10:30#`, `#10:30:15#`.
- **Costanti**: `true`, `false`, `nil`.

Parole riservate, che non possono essere nomi:

```
abstract all and any array assert assume begin bool builtin case catch class clocktime const date datetime
dict Dict div downto each else elseif end enum event exists false finally float for from func generator if iif implies
import in inherited int invariant is law local mod modifies module native nil not observer old or post pre proc pure
raise reads repeat result step str switch test this thismodule thread to true try tuple type until var while with yield
```

Attenzione a `test`, `result`, `step`, `type`, `date`, `old`, `all`, `in`, `is`: sono nomi che viene spontaneo usare.

## 4. Tipi e variabili

| tipo | esempio | note |
|---|---|---|
| `int` | `42` | 64 bit con segno; se trabocca è l'errore `integer overflow` |
| `float` | `2.5` | un `int` diventa `float` da solo dove serve un `float` |
| `str` | `"ciao"` | UTF-8; lunghezze e posizioni in caratteri |
| `bool` | `true` | |
| `date`, `datetime`, `clocktime` | `#2026-12-24#` | |
| `array[T]` | `[1, 2]` | |
| `dict[T]` | `{"a": 1}` | `T` è il tipo dei valori; le chiavi sono sempre stringhe |
| `tuple[T1, T2]` | `\|1, "a"\|` | lunghezza fissa |
| `any` | | qualunque valore |
| `T1\|T2` | `int\|str` | unione |
| `(R: P1, P2)`, `(P1, P2)` | `(int: int)` | una func (il risultato è prima di `:`), una proc |

- **Ogni tipo ammette `nil`.** Una variabile senza valore iniziale vale `nil`, e `nil + 1` è un errore: dai sempre un
  valore iniziale, o scrivi `var default int n, m`: parte dal valore vuoto del tipo (`0`, `0.0`, `false`, `""`, `[]`, `{}`; non per
  classi, enum, unioni e tuple; senza `:=`). Un attributo `var default` con quel valore non viene scritto da `Save`.
- **`T!` rifiuta `nil`**: `int!`, `array[str!]`. È la forma consigliata per i parametri obbligatori. Una variabile `T!` va assegnata prima di
  leggerla, e un attributo `T!` deve avere un valore dalla dichiarazione o da `Init`: altrimenti con `-c` è un errore.
- `const int! MAX := 10` è una costante, anche in profondità: un array costante non si può modificare.
- Una variabile dichiarata in un blocco (`if`, `for`, ...) esiste solo lì. Dentro un blocco non si può ridichiarare un nome
  del corpo che lo contiene; una func invece può avere una variabile con il nome di una del modulo.

```cpl2
var int x := 1, y := 2
var float media := (x + y) / 2.0
var str! nome := "Ada"
const int! MAX := 10
type int|str codice
var codice c := "A1"
? x, " ", y, " ", media, " ", nome, " ", MAX, " ", c
? (c is str), " ", (c is int)
c := 7
? c, " ", (c is codice), " ", (nil is int), " ", c <> nil
```
```output
1 2 1.5 Ada 10 A1
true false
7 true false true
```

## 5. Espressioni

Precedenza, dalla più forte:

| livello | operatori |
|---|---|
| 1 | `not`, `-` unario |
| 2 | `*`, `/`, `div`, `mod` (anche `%`) |
| 3 | `+`, `-` |
| 4 | `=`, `<>`, `<`, `<=`, `>`, `>=` |
| 5 | `and` |
| 6 | `or` |
| 7 | `implies` |

- **`/` dà sempre un `float`**, anche fra due `int` (`7 / 2` è `3.5`, `6 / 2` è `3.0`). La divisione intera è `div`: `7 div 2` è `3`.
- `and`, `or`, `implies` valutano il secondo operando solo se serve: `i < a.Len and a[i] > 0` è sicuro.
- `a <= b < c` si può scrivere, con al massimo tre termini e solo con `<` e `<=`.
- `iif(condizione, a, b)` è l'espressione condizionale, e valuta solo il ramo scelto.
- `+` somma numeri o unisce stringhe. Non unisce array.
- `=` confronta valori semplici e istanze. Fra array o dict è un errore, e anche fra tipi diversi (`1 = "1"`). Con `nil`
  funziona sempre.
- **`Str(v)` è il testo di un valore**, lo stesso che stampa `?`; `Str(nil)` è `"nil"`. `v.Print()` dà lo stesso testo, ma su `nil` è un errore. 
- **Da testo a numero**: `IntVal(s)`, `FloatVal(s)`, e `Val(s)` che dà un `int` o un `float` secondo il testo. Se `s` non è
  tutto un numero danno `nil`, o il secondo argomento: `IntVal("12abc")` è `nil`, `IntVal("x", 0)` è `0`. Non lanciano errori.
- **`Max(...)` e `Min(...)`** prendono quanti valori si vuole, di tipo confrontabile, e saltano i `nil`; per un array `Max(a!)`.
- `mod` vale anche con i `float` (`7.5 mod 2` è `1.5`); `div` solo fra `int`.

```cpl2
? 7 / 2, " ", 7 div 2, " ", 7 mod 2, " ", -7 div 2, " ", 2 * 1.5
? 1 < 2 and not (3 = 4), " ", 0 <= 5 < 10
? iif(3 > 2, "si", "no")
? IntVal("12") + 1, " ", FloatVal("2.5"), " ", Val("abc"), " ", IntVal("abc", 0), " ", Max(3, 7, 5), " ", 7.5 mod 2
? "n = " + Str(42) + ", " + Str(1.5) + ", " + Str([1, 2])
var int totale := (1 +
  2 +
  3)
? totale
```
```output
3.5 3 1 -3 3.0
true true
si
13 2.5 nil 0 7 1.5
n = 42, 1.5, [1,2]
6
```

## 6. Istruzioni

### Condizioni

`elseif` è una parola sola. In uno `switch` non c'è caduta nel caso successivo; un `case` può avere più costanti, solo
costanti. `switch type` sceglie sul tipo. `switch state o` sceglie sullo stato di un oggetto (sezione 9): `case Opened, Closed`, `case nil`.

```cpl2
proc classifica(any v)
  switch type v
    case int, float
      if v < 0
        ? v, " negativo"
      elseif v = 0
        ? "zero"
      else
        ? v, " positivo"
      end
    case str
      switch v
        case "a", "e", "i", "o", "u"
          ? v, " vocale"
        else
          ? v, " altro"
      end
    case nil
      ? "niente"
    else
      ? "non so"
  end
end
classifica(-3)
classifica(0)
classifica("e")
classifica("b")
classifica(nil)
classifica([1])
```
```output
-3 negativo
zero
e vocale
b altro
niente
non so
```

### Cicli

Scrivi il tipo nella testa del ciclo: dichiara la variabile, che esiste solo nel ciclo. Gli estremi di `for` sono
compresi, e con `downto` il passo è negativo.

```cpl2
for int i := 1 to 3
  ? "i ", i
end
for int i := 10 downto 0 step -5
  ? "j ", i
end
var array[str] nomi := ["Ada", "Bo"]
for each str n, int pos in nomi
  ? pos, " ", n
end
for each int v in [5, -1, 8] with v > 0
  ? v
end
var int k := 3
while k > 0
  k := k - 1
end
repeat
  k := k + 2
until k >= 5
? k
```
```output
i 1
i 2
i 3
j 10
j 5
j 0
0 Ada
1 Bo
5
8
6
```

- In `for each v, k in x`, `k` è l'indice per un array e la chiave per un dict: **prima il valore, poi la chiave**.
- L'ordine di visita di un dict non è garantito. Per un ordine certo: `for each str k in d.Keys()`, che è ordinato.
- Un array si segue dal vivo: non aggiungere elementi all'array che stai visitando.
- Dopo la collezione, in qualunque ordine e ciascuna una volta: `with cond` **salta** l'elemento se è falsa; `while cond` **chiude** il ciclo se è
  falsa, prima del corpo; `until cond` **chiude** il ciclo se è vera, dopo il corpo. `until` non vede le variabili dichiarate nel corpo.

### Uscire prima da un ciclo o da una func

Senza `break` e `return` si usa la condizione del `while`, `while` o `until` nella testa di un `for each`, oppure `all` / `exists`.

```cpl2
-- la posizione di v in a, -1 se non c'e'
func int! cerca(array[int]! a, int! v)
  var int! i := 0
  while i < a.Len and a[i] <> v
    i := i + 1
  end
  result := iif(i < a.Len, i, -1)
end

func bool! primo(int! n)
  result := n >= 2
  var int! d := 2
  while result and d * d <= n
    result := n mod d <> 0
    d := d + 1
  end
end

? cerca([4, 8, 15], 8), " ", cerca([4], 9)
? primo(97), " ", primo(91)
? (all int x in [2, 4] : x mod 2 = 0), " ", (exists int i := 1 to 9 : i * i = 49)
var int somma := 0
for each int v in [40, 70, 5] until somma > 100
  somma := somma + v
end
? somma, " ", [v for each int v in [1, 2, 9, 3] while v < 5]
```
```output
1 -1
true false
true true
110 [1,2]
```

Il caso particolare si scrive con `if` / `else`, non con un'uscita anticipata.

### Generatori

Una func con `generator` dopo i parametri consegna molti valori, uno alla volta, con `yield`. Il tipo della firma è quello **di un elemento**; la
chiamata dà un `generator[T]` e non esegue ancora il corpo. Può non finire mai: lo chiude chi consuma.

```cpl2
func int quadrati(int! n) generator
  pre n >= 0
  var int! i := n
  while true
    yield i * i
    i := i + 1
  end
end

for each int v in quadrati(3) while v < 30
  ? v
end
var generator[int]! g := quadrati(1)
? g.Next(), " ", g.Next(), " ", g.Eof()
g.Close()
? g.Eof()
```
```output
9
16
25
1 4 false
true
```

- `Next()` oltre la fine è un errore: prima si guarda `Eof()`. `Close()` lo ferma. Si scorre una volta sola: per ricominciare si richiama la func.
- `yield` solo nel corpo del generatore, mai dentro `try`/`catch`/`finally`. Niente `result`, `post`, parametri `@`.

### Thread

`start f(x)` esegue una func o una proc scritta in cpl2 in un thread e dà un `thread[T]` (`thread` per una proc). I thread girano
**insieme**, uno per core: servono per fare calcoli più in fretta e per aspettare più cose (programmi, pipe, socket, `time.Sleep`). L'ordine fra due thread
che non si aspettano (`Join`, `Result`, `own`, canali) non è prevedibile, stampe comprese. `own` in un ciclo stretto rallenta: accumula in una variabile locale.

```cpl2
var array[int] coda := [3, 4, 5] shared
var int totale := 0 shared

proc lavora()
  var bool! avanti := true
  while avanti
    var int! k := 0
    own coda
      if coda.Len > 0
        k := coda.Remove(0)
      end
    end
    avanti := k > 0
    own totale
      totale := totale + k
    end
  end
end

func int somma(array[int]! a)
  result := 0
  for each int! x in a
    result := result + x
  end
end

Join([start lavora() for each int i in [1, 2]])
own totale
  ? totale
end
var array[int] dati := [1, 2, 3]
var thread[int] t := start somma(dati.Clone())
? t.Result(), " ", dati.Len
```
```output
12
6 3
```

- `t.Join()` aspetta, `t.Result()` aspetta e dà il risultato, `t.Finished()`; `Join(tt)` li aspetta tutti, `JoinAny(tt)` dà la posizione del primo finito.
  Un errore del thread esce da `Join` e `Result`.
- **Gli argomenti si cedono**: un array, un dict, un'istanza, un file passati a un thread non si usano più da chi li ha passati (`the value was handed over
  to a thread at m:3`). Per tenerli: `x.Clone()`, o una `const`.
- Un thread non usa le variabili di modulo, tranne le costanti e quelle `shared`. `shared` va dopo la lista, solo a livello di modulo, e la variabile si usa
  **solo dentro** `own x ... end`, anche nel codice del modulo. Niente `own`, `Join` o `Result` dentro un `own`.
- `own coda when coda.Len > 0` aspetta che la condizione sia vera, poi esegue il corpo.
- Dopo `end` di `own` un oggetto letto dalla variabile non vale più, se è ancora dentro la variabile: si legge un numero o una stringa, si fa `Clone()`, o si
  toglie con `Remove`.

Per passare valori da un thread all'altro, un canale:

```cpl2
proc produci(channel[array[int]]! c, int! n)
  for int i := 1 to n
    c.Send([i, i * i])
  end
  c.Close()
end

var channel[array[int]]! c := channel[array[int]](10)
start produci(c, 3)
for each array[int] v in c
  ? v
end
```
```output
[1,1]
[2,4]
[3,9]
```

- `channel[T](n)`: al massimo `n` valori in attesa. `c.Send(v)` aspetta un posto; `for each`, `c.Next()`, `c.Eof()` aspettano un valore; `c.Close()`; `c.Len`.
- Chi scrive chiude quando ha finito, altrimenti chi legge ha `all threads are waiting`. Con più scrittori chiude chi li ha aspettati con `Join(tt)`.
- `Send` cede il valore, come `start`: `the value was sent to a channel at m:3`. Il canale no: lo usano tutti i thread a cui è stato passato.
- `start max 8 f(x)` (un numero o un nome) crea il thread solo se quelli vivi sono meno di 8, se no esegue `f(x)` subito nel thread corrente; il valore è sempre un `thread[T]`, con le stesse regole. Quando non c'è posto costa quasi come una chiamata normale, anche in `native auto` se il thread sta in una variabile locale `thread[T]`. Per le ricorsioni, con una soglia sotto cui si chiama la func normale (lavori di almeno un millisecondo). Mai su un generatore, dentro `own`, o su una func che aspetta qualcosa da chi la lancia.
- `start pool 4 f(x)` mette il lavoro in coda e prosegue: al massimo 4 per volta, in ordine. È sempre un `thread[T]`; `Result()` su un lavoro ancora in coda lo esegue subito. Per tanti lavori indipendenti. Il numero è almeno 1; mai su un generatore.
- `start g(x)` con `g` generatore dà direttamente il canale: `for each int x in start conta(3)`. Si chiude da solo e porta a chi legge gli errori del corpo.
  `yield` lì cede il valore, come `Send`.
- Con `!` serve un nome: `type channel[int!] numeri`, poi `numeri(10)`. Un canale non si usa dentro `own`.

## 7. Func e proc

- `result` vale `nil` finché non è assegnato; si può leggere e riassegnare.
- Default: `int b := 10`. Argomenti per nome: `f(b := 3)`, con `:=`.
- Per riferimento: `int@ x` nella firma e `@v` nella chiamata.
- Numero variabile di argomenti: `int v ...` riceve un array. `f(a!)` passa gli elementi di `a` come argomenti.
- Un parametro non passato vale il default o `nil`; passarne troppi è un errore.
- **Array, dict e istanze si passano per riferimento**: la func modifica quelli di chi chiama. Per una copia: `a.Clone()`.
- Una func è un valore: si passa per nome, senza parentesi. Al posto di una lambda si scrive una func del modulo.
- Una func può chiamarne una scritta più avanti nel file, purché la prima chiamata a livello di modulo venga dopo
  tutte e due.

```cpl2
func int! potenza(int! base, int! esp := 2)
  result := 1
  for int i := 1 to esp
    result := result * base
  end
end

proc scambia(int@ a, int@ b)
  var int t := a
  a := b
  b := t
end

func int! somma(int! v ...)
  result := 0
  for each int! x in v
    result := result + x
  end
end

func array[int] trasforma(array[int]! a, (int: int)! f)
  result := [f(x) for each int x in a]
end

func int doppio(int n)
  result := n * 2
end

? potenza(5), " ", potenza(2, 10), " ", potenza(esp := 3, base := 2)
var int x := 1, y := 2
scambia(@x, @y)
? x, " ", y
? somma(), " ", somma(1, 2, 3), " ", somma([4, 5]!)
? trasforma([1, 2, 3], doppio)
```
```output
25 1024 8
2 1
0 6 9
[2,4,6]
```

## 8. Array, dict, tuple, stringhe

| tipo | operazioni |
|---|---|
| `array` | `a[i]`, `a[i] := v`, `a.Len`, `a.Append(v)`, `a.Insert(i, v)`, `a.Remove(i)` (dà l'elemento tolto), `a.Sort()`, `a.Sort(f)`, `a.Clone()` |
| `dict` | `d[k]` (errore se manca), `d[k] := v`, `d.Has(k)`, `d.Get(k, altrimenti)`, `d.Remove(k)`, `d.Keys()` (ordinate come testo), `d.Values()`, `d.Len`, `d.Clear()`, `d.Clone()` |
| `tuple` | `t[i]`, `t.Len`, `t.ToArray()` |
| `str` | `s.Len`, `s.Left(n)`, `s.Right(n)`, `s.Substr(inizio, quanti)`, `s.At(cerca)` (`-1` se manca), `s.RAt(cerca)`, `s.Upper()`, `s.Lower()`, `s.Trim()` |

- **Il carattere `i` di una stringa è `s.Substr(i, 1)`**: `s[i]` è un errore. Il codice di un carattere è `Asc(c)`,
  l'inverso è `Chr(n)`.
- Le chiavi di un dict sono il valore stampato: `d[1]` e `d["1"]` sono la stessa.
- `a.Sort()` ordina sul posto secondo `<` (`nil` all'inizio) e restituisce `a` stesso, non una copia. Per un altro ordine, `a.Sort(f)`: `f`
  **deve** dichiarare `<Compare[T]>`, essere `pure`, avere risultato `int!` e tornare solo `-1`, `0` o `1` (non `a - b`). `Compare` è predefinita, con le
  sue leggi: `test f for each [campioni]` le prova.
- **Non ci sono** `Reverse`, `Slice`, `Join`, `Split`, `Contains`, `Replace`, né `a[1:3]`: si scrivono. Alcune sono
  nella sezione 13.
- Matrice: `m[r, c]` è `m[r][c]`. Le righe devono essere array distinti: `[[0 for each int c in r] for each ...]`, o un
  `Append([])` per riga.
- Comprensioni: `[e for each T x in a with cond]`, `{k: v for each T v, str k in d}`. Sorgente è sempre una collezione,
  mai un intervallo. Accettano anche `while` (l'elemento che chiude è escluso) e `until` (è incluso).

```cpl2
var array[int] a := [3, 1, 2]
a.Append(9)
a[0] := 7
? a, " ", a.Len
? a.Remove(1)
? a
var dict[int] eta := {"Ada": 36}
eta["Bo"] := 20
eta["Bo"] := eta.Get("Bo", 0) + 1
for each str k in eta.Keys()
  ? k, " ", eta[k]
end
? eta.Has("Cy"), " ", eta.Get("Cy", -1)
? [x * x for each int x in a with x > 2]
func int! lunghe(str! a, str! b) <Compare[str!]> pure
  result := iif(a.Len > b.Len, -1, iif(a.Len < b.Len, 1, 0))
end
test lunghe for each ["re", "casa", "a", "io"]
? [5, 2, 9].Sort(), " ", ["re", "casa", "a"].Sort(lunghe)
var array[array[int]] m := [[1, 2], [3, 4]]
m[1, 0] := 30
? m
var tuple[int, str] t := |1, "uno"|
? t[1]
var str s := "perché no"
? s.Len, " ", s.Left(6).Upper(), " ", s.Substr(7, 2), " ", s.At("no"), " ", s.Substr(1, 1)
```
```output
[7,1,2,9] 4
1
[7,2,9]
Ada 36
Bo 21
false -1
[49,81]
[2,5,9] [casa,re,a]
[[1,2],[30,4]]
uno
9 PERCHÉ no 7 e
```

Un contenitore ricorda il tipo con cui è nato: un `array[int]` rifiuta una stringa anche se lo si usa da una variabile
`array[any]`.

## 9. Classi

- Attributi con `var`, metodi con `func` e `proc`. Il costruttore è `proc Init`; l'istanza si crea con `C(args)`, **senza
  `new`**.
- Nei metodi gli attributi si usano per nome; `this.x` serve se un parametro ha lo stesso nome. Non c'è `self`.
- Derivare: `class B(A)`. Chiamare la versione della base: `inherited(args)`. L'`Init` della base **non** parte da solo se
  la derivata ha il suo.
- Un metodo ridefinito tiene la **stessa firma** (nomi e tipi dei parametri, `func` o `proc`); il risultato può essere più
  stretto, i parametri aggiunti in fondo vogliono un default. Per restringere un parametro la base si dichiara
  `class A not liskov`; allora una derivata può anche restringere un attributo: `redef Tipo x`. `class A liskov` è uguale a `class A`. Vale anche per `<I>`.
  In una classe `not liskov` un solo membro si promette con `liskov` dopo i parametri o dopo la lista: `proc Salva() liskov`, `var int x liskov`.
  Dopo `liskov` e `not liskov` si può scrivere il motivo: `: "testo"`.
- Un metodo ridefinito deve rispettare anche i `post` della base (con i valori passati da chi chiama), altrimenti `m.D.p does not
  keep the post of m.C.p`. I `pre` della base non si ereditano; uno più severo è un errore di progetto che trova `verify`.
- Interfaccia: metodi `abstract`, senza corpo né `end`; una classe la dichiara con `class C <I>`. `I` può essere una classe
  qualunque: `C` deve avere i suoi metodi e attributi non `local` (e non `local` nemmeno in `C`), tranne `Init` e `Done`.
- Delega: `class ConScrollbar <Finestra>` con `var Finestra! f delegate` inoltra a `f` i metodi e gli attributi di `Finestra` che la classe non scrive
  (`s.width` è `s.f.width`). Serve `<I>`. Nei metodi inoltrati `this` è `f`. `get_width`/`set_width` prendono il posto dell'attributo. Nei metodi della
  classe si scrive `f.x`, non `x`. `Init`, `Done`, `Clone`, `Print` non si inoltrano.
- Attributo con il nome in una stringa, solo se la classe lo dichiara già: `o.LoadAttr("x")` (di un metodo dà il metodo, che si può chiamare),
  `o.StoreAttr("x", v)` (il tipo si controlla sempre), `o.AttrType("x")` (il tipo dichiarato). Se il nome si conosce si scrive `o.x`.
- Metodi speciali: `Eq(o)` per `=`, `Slice(i)` per `c[i]`, `Storeslice(i, v)` per `c[i] := v`, `get_x()` e `set_x(v)` per la
  proprietà `x`, `func str Print() pure` per il testo di `? c` e `Str(c)` (senza, `<instance of modulo.C>`), `Call(...)` per
  `c(...)`, `proc Done()` quando l'oggetto è rilasciato (in un momento non prevedibile; `c.Done()` subito, una volta sola).
- `var int x local` rende `x` visibile solo dentro la classe.

```cpl2
class forma
  func float! area() abstract
end

class rettangolo <forma>
  var float! base := 0.0
  var float! altezza := 0.0
  proc Init(float! base, float! altezza)
    this.base := base
    this.altezza := altezza
  end
  func float! area()
    result := base * altezza
  end
  func bool Eq(rettangolo o)
    result := base = o.base and altezza = o.altezza
  end
end

class quadrato(rettangolo)
  var str nome := "quadrato"
  proc Init(float! lato)
    inherited(lato, lato)
  end
  func str descrizione()
    result := nome + iif(area() > 10, " grande", " piccolo")
  end
end

var array[forma] forme := [rettangolo(2, 3), quadrato(4)]
for each forma f in forme
  ? f.area()
end
var quadrato q := quadrato(4)
? q.descrizione(), " ", (q is rettangolo), " ", q = rettangolo(4, 4), " ", q.base
```
```output
6.0
16.0
quadrato grande true true 4.0
```

### Stati

Nel corpo di una classe `with <condizione> Nome ... end` dichiara uno stato: i metodi scritti dentro si chiamano solo quando la
condizione è vera. `o.Nome` è un `bool`, `classe.Nome` un tipo. `state o.Nome` ferma il programma se `o` non è in quello stato
(con un messaggio: `state o.Nome : "testo"`).
`A >> B` in fondo a una firma vuol dire: all'inizio vale `A`, alla fine vale `B`.

```cpl2
class canale
  var bool! aperto := false
  with aperto Opened
    func str! leggi()
      result := "riga"
    end
  end
  with not aperto Closed
    proc apri() >> Opened
      aperto := true
    end
  end
  proc chiudi() Opened >> Closed
    aperto := false
  end
end
var canale c := canale()
? c.Closed
c.apri()
state c.Opened
? c.leggi()
switch state c
  case Opened
    c.chiudi()
  case Closed, nil
    ? "niente da chiudere"
end
? c.Opened
```
```output
true
riga
false
```

### Eventi

`event nome(parametri)` è una proc senza corpo: chiamarla esegue tutti gli osservatori collegati. La chiama solo la classe (o il modulo) che la
dichiara. `proc p(...) observer x.nome` gira quando emette l'oggetto che sta nell'attributo `x`: assegnare `x` collega, `nil` scollega; non c'è
niente da registrare. Con `until cond` gli altri osservatori non girano più quando `cond` è vera. `modifies nil` promette che gli osservatori non
toccano chi emette (lo controlla `verify`).

```cpl2
class Finestra
  event chiusura(bool!@ annulla) modifies nil until annulla
  proc chiudi()
    var bool! no := false
    chiusura(@no)
    ? iif(no, "resta aperta", "chiusa")
  end
end
class Editor
  var Finestra w
  proc chiede(bool!@ no) observer w.chiusura
    no := true
  end
end
var Finestra! f := Finestra()
var Editor! e := Editor()
f.chiudi()
e.w := f
f.chiudi()
```
```output
chiusa
resta aperta
```

### Generici ed enum

I parametri di tipo stanno fra quadre **prima** del nome: `class [T] pila`, `func [T] T primo(...)`. Una classe si usa con
il tipo scritto, `pila[int]()`; per una func di solito si deduce dagli argomenti.

```cpl2
class [T] pila
  var array[T] dati := []
  proc push(T v)
    dati.Append(v)
  end
  func T pop()
    result := dati.Remove(dati.Len - 1)
  end
  func bool vuota()
    result := dati.Len = 0
  end
end
var pila[int] p := pila[int]()
p.push(1)
p.push(2)
? p.pop(), " ", p.vuota()

func [T] T ultimo(array[T] a)
  result := a[a.Len - 1]
end
? ultimo(["x", "y"])

enum colore rosso, verde, blu
var colore c := colore.verde
? c, " ", c = colore.rosso
switch c
  case colore.verde
    ? "prato"
end
```
```output
2 false
y
colore.verde false
prato
```

## 10. Errori

`raise(v)` lancia qualunque valore. `catch (T e)` prende i valori di tipo `T`; `catch (error e)` prende tutto, anche gli
errori a runtime. Almeno un `catch` o il `finally` ci vuole; il tipo e il nome nel `catch` sono obbligatori.

```cpl2
func int! dividi(int! a, int! b)
  if b = 0
    raise("divisione per zero")
  end
  result := a div b
end

try
  ? dividi(10, 2)
  ? dividi(1, 0)
catch (str s)
  ? "preso: ", s
finally
  ? "fatto"
end

try
  var array[int] a := [1]
  ? a[5]
catch (error e)
  ? "riga ", e.Line(), ": ", e.Message()
end
```
```output
5
preso: divisione per zero
fatto
riga 19: array: index 5 out of range
```

## 11. Contratti, leggi e test

- `pre` e `post` vanno all'inizio del corpo (i `post` anche alla fine). `old.x` nel `post` è il valore di `x`
  all'ingresso. Forma breve sulla firma: `precondizione >> postcondizione`.
- `assert cond : "messaggio"` è un'istruzione, senza parentesi.
- I contratti si valutano solo con `-c` o `--contracts`: per un controllo che serve sempre usa `if` con `raise`.
- `invariant cond` va all'inizio del corpo di un ciclo, o in una classe.
- `pure`, dopo i parametri, dichiara una func senza effetti. Nei contratti si possono chiamare solo func `pure`.
- `reads a, b` e `modifies c`, nello stesso punto, dicono quali variabili del modulo (o moduli importati) la funzione legge e modifica, comprese le
  funzioni che chiama; `nil` è nessuna. In un metodo anche gli attributi: `modifies this.n`, o `this` per tutti. Non si combinano con `pure`. Le controlla `verify`, non l'interprete; sono facoltative. Con `modifies ?` la
  lista la scrive `elaborate`.
- `test f(args) = valore` è una prova, eseguita solo con `-c` (o `--laws`). Scrivine per ogni func: è il modo previsto di
  provare il codice.

```cpl2
func int! fattoriale(int! n) pure 0 <= n <= 20 >> result >= 1
  result := 1
  for int i := 2 to n
    result := result * i
  end
end
test fattoriale(5) = 120
test fattoriale(0) = 1

class conto
  var int! saldo := 0
  invariant saldo >= 0 : "saldo negativo"
  proc preleva(int! n)
    pre n > 0
    post saldo = old.saldo - n
    saldo := saldo - n
  end
end

var conto c := conto()
c.saldo := 10
c.preleva(4)
? c.saldo
try
  c.preleva(100)
catch (error e)
  ? e.Message()
end
try
  fattoriale(-1)
catch (error e)
  ? e.Message()
end
```
```output
6
preleva: invariant: saldo negativo
pre: 0 <= n <= 20
```

### Richieste e domande: `-?` e `=?`

`-? "che cosa deve fare"` segna del codice da scrivere (eseguito, è un errore). `=? "che cosa dovrebbe fare"` è una
domanda sul codice che segue: solo come prima istruzione di un corpo, di un `begin` o di una classe, prima di `pre` e `post`; a runtime non
fa niente. L'esito e l'impronta che la seguono (`ok #3f2a91c0`) li scrive il comando `elaborate`: **non inventarli e non
modificarli**. Come rispondere a `elaborate`: `docs/elaborazione in cpl2.md` 5.

```cpl2
func int! doppio(int! n)
  =? "il doppio di n"
  post result = n + n
  result := n * 2
end
? doppio(4)
```
```output
8
```

In testa a una classe `=?` parla di tutta la classe; `-?` può esserne il corpo, da solo. Le prove di una classe sono leggi con il corpo, eseguite da
`test` (con `--laws`); in un `post` si chiamano solo metodi `pure`, quindi il risultato degli altri va prima in una variabile. Se la classe è generica
la legge scrive gli argomenti (`fvector[3]()`):

```cpl2
class pila
  =? "una pila di interi"
  var array[int]! v := []
  proc Push(int! x)
    v.Append(x)
  end
  func int! Pop()
    result := v.Remove(v.Len - 1)
  end
end
law pila.lifo(int! x, int! y)
  var pila p := pila()
  p.Push(x)
  p.Push(y)
  var int! cima := p.Pop()
  post cima = y
end
test pila for each [1, 2]

var pila p := pila()
p.Push(4)
? p.Pop()
```
```output
4
```

## 12. Moduli, file, matematica, date

`import geo` carica `geo.cpl` dalla stessa cartella; i suoi nomi si usano con il prefisso. `from geo import area` li copia
senza prefisso. Un `import` si scrive su una riga propria, di solito in cima. `import geo.base` carica `geo/base.cpl`, e
si usa con il nome intero: `geo.base.x`; `import geo.altro` aggiunge `geo.altro`. Dentro `geo/` si scrive `import base` e `base.x`, ed è lo
stesso modulo. Errori e stampe usano il nome completo,
`geo.base`. `module local`, prima istruzione di `geo/base.cpl`, lo rende interno: lo importano solo i moduli di `geo/` e
`geo.cpl`; per gli altri l'errore è `module geo.base is local to geo`. Un modulo che non è accanto a chi lo importa si cerca nelle cartelle
di `--path` (`./cpl2 -p ../comuni prog`, ripetibile) e poi in `lib/`, accanto all'interprete.

```cpl2 file=geo.cpl
const float! PI2 := 6.28
func float! perimetro(float! r) pure
  result := PI2 * r
end
```
```cpl2
import geo, math, file
from math import Sqrt

? geo.perimetro(2.0), " ", Sqrt(16.0), " ", math.Round(2.6), " ", math.Max(3, 7)

var file.File f := file.File()
f.Open("prova.txt", "w")
f.WriteLine("uno")
f.WriteLine("due")
f.Close()
f.Open("prova.txt")
while not f.Eof()
  ? f.Read()
end
f.Close()
? file.Exist("manca.txt")

var date d := #2026-12-24#
? d.AddDays(8), " ", d.Format("DD/MM/YYYY"), " ", d.DaysTo(#2027-01-01#), " ", d.Year()
? d.AddMonths(1) > d, " ", MakeDate(2026, 2, 28).IsLeapYear()
```
```output
12.56 4.0 3 7
uno
due
false
2027-01-01 24/12/2026 8 2026
true false
```

- **`math`**: `Pi`, `E`, `Inf`, `Abs`, `Min`, `Max`, `Clamp`, `Sign`, `Pow`, `Sqr`, `Sqrt`, `Cbrt`, `Hypot`, `Exp`, `Ln`, `Log`,
  `Log2`, `Sin`, `Cos`, `Tan`, `Arcsin`, `Arccos`, `Arctan`, `Arctan2`, `Power`, `Root`, `Floor`, `Ceil`, `Round`, `Trunc`, `Rand`, `Randomize`, `Gcd`, `Lcm`, `IsNan`.
- **`file`**: `Open(nome, modo)` (`nil` se non si apre), `Exist`, `Size`, `File`, `MemFile`. Su un `File`: `Open`, `Close`, `Read` (una
  riga), `ReadAll`, `Write(testo, newline := true)` (**va a capo**; `f.Write(s, false)` no), `WriteLine`, `Eof`, gli stati `Opened`, `Closed`, `Readable`, `Writable` (`f.Opened`, `state f.Opened`, tipo `file.File.Opened`), `Save(valore)`, `Retrieve(fallback)`,
  `SaveTerm()`, `RetrieveTerm()` (fine di un gruppo di valori: lì `Retrieve(fallback)` dà `fallback`, o `nil`, e non avanza),
  `SaveHeader(nome, major, minor)`, `RetrieveHeader(nome, major, minor, raiseerror)` (`bool`), `QueryHeader(@nome, @major, @minor)` (`bool`).
- **`time`**: `time.Date()`, `time.ClockTime()`, `time.DateTime()` sono data e ora di adesso, `time.Milliseconds()` il tempo dall'avvio, `time.Sleep(ms)` aspetta.
  `time.Timer(ms, once := false, at := #18:30#)` emette l'evento `elapsed()` (`proc f() observer t.elapsed`), ma **solo durante** `time.Sleep`, `term.Key`,
  `tui.Run` e `ipc.Serve`; `t.Stop()` lo spegne.
- **`socket`** (TCP): `var socket.Socket! s := socket.Socket()`. Chi ascolta: `s.Bind(porta)` (solo da questa macchina; `s.Bind(porta, "0.0.0.0")`
  dalla rete), `s.Listen(conn)`, `s.Accept()` (un `Socket`, o `nil`). Chi chiama: `s.Connect(server, porta)`. Messaggi: `Send(testo)`,
  `Recv()`; testo libero: `Write(testo, newline := true)` (va a capo; `false`: il testo com'è), `ReadLine()`, `Read(byte)`, `ReadAll()`. `Close()`, `SetTimeout(millisecondi)`. `Bind`, `Listen`,
  `Connect`, `Send`, `Write` danno `false` se non riescono, `Accept` e le letture `nil` (anche alla fine della connessione): **guarda sempre il
  risultato**; il motivo è in `s.Error`, `s.TimedOut` dice se il tempo è scaduto. Stati `Closed`, `Bound`, `Listening`, `Connected`; un metodo nello
  stato sbagliato è un errore (`Send: the socket is not connected`). `s.Port`, `s.Addr`.
- **`zip`** (archivi): `var zip.Zip! z := zip.Zip()`, `z.Open("a.zip")` in lettura, `z.Open("a.zip", "w")` nuovo, `"a"` per aggiungere: `false` se non riesce,
  il motivo in `z.Error`. Leggere: `z.Dir()` (i nomi), `z.Has(nome)`, `z[nome]` (un `file.MemFile`: `z["a.txt"].ReadAll()`; un errore se manca),
  `for each any f, str nome in z`, `z.ExtractFile(nome, dove)`, `z.Extract(cartella)` (`false` se uno non riesce o ha un nome che esce dalla cartella).
  Scrivere: `z.CompressFile(file, nome)`, `z.Compress(cartella, "*.txt")`, poi `z.Close()`. Stati `Opened`, `Closed`, `Readable`, `Writable`.
- **`os`** (file, cartelle, programmi): `Exist`, `IsDir`, `IsLink`, `Copy(da, a)`, `Move`, `Rename`, `Delete`, `Md`, `Rd`, `Cd` danno un `bool`; `os.Dir("doc/*.txt")` i nomi
  (`"doc/"` tutto, `nil` se la cartella manca). Il motivo di un `false` o `nil` è `os.Error()`. `os.Exec(["git", "status"], wait := true)` dà il codice di uscita
  (`nil` se non parte); con una `str` al posto dell'array passa dalla shell. Senza `wait` dà il pid, per `os.Wait(pid, ms)`. Per leggere l'uscita:
  `var file.Pipe! p := file.Pipe()`, `output := p`, poi `p.Read()`, `p.ReadAll()`, `p.Eof()`, e `p.Close()` prima di riusarlo. Per scrivergli, senza `wait`:
  `input := a`, `a.Write(riga)` (va a capo), `a.Close()`.
- **`file`**, nomi e date: `Path("a/b.txt")` = `a/`, `Name` = `b`, `Ext` = `.txt`, `Time(nome)` (`datetime`, o `nil`), `SetTime`, `Touch`.
- **`param`** (riga di comando): `param.Args()` è l'`array[str]` degli argomenti, opzioni comprese; `param.Opt("v")` dice se c'è `-v` o `--v`;
  `param.Val("n")` è il testo di `-n=5` o `-n5`, `nil` se manca: per un numero `IntVal(param.Val("n"), 10)`. `param.WorkingPath()` è la cartella del
  programma, con la barra finale. Le opzioni dell'interprete vanno prima del programma: `./cpl2 -c prog -v`.
- **`ipc`** (oggetti di un altro programma, stessa macchina): `ipc.Register("conto", Conto(), group := "")` offre un'istanza (dà un `ipc.Server`, `nil` se il
  nome è usato), `ipc.Serve()` serve le chiamate finché ci sono server (`ipc.Serve(ms)` al massimo `ms` millisecondi), `s.Unregister()` la toglie. Di là:
  `var ipc.Proxy c := ipc.Object("conto")` (`nil` se non c'è; `timeout := ms`), poi `c.Versa(5)`. Argomenti e risultati sono copie, niente `@x`; un errore
  del metodo arriva a chi chiama. `ipc.Servers(group := "g")` è l'elenco dei nomi. `Register(..., multithread := true)` o `threads := 8` (il massimo) eseguono
  ogni chiamata in un thread: l'oggetto deve essere `const`, e quello che cambia sta in variabili `shared`.
- **`term`** (terminale a schermo intero): `term.Open(mouse := false)` (`false` se non c'è un terminale), poi a ogni giro `term.Draw(righe, stili, riga, colonna)`
  con **tutto** lo schermo come `array[str]`, e `k := term.Key()`: un carattere, o `enter`, `esc`, `tab`, `backspace`, `up`, `pagedown`, `f1`, `ctrl-s`, `shift-tab`,
  `resize`, `click` (con `term.MouseRow()`, `term.MouseCol()`); `term.Key(ms)` dà `nil` se il tempo scade. `stili` ha per ogni riga un nome di stile per carattere:
  `term.Style("t", fore := "yellow", back := nil, bold := true)`. `term.Width()`, `term.Height()`; per incolonnare `term.Fit(testo, colonne)` e
  `term.TextWidth(testo)`, non `Len`. `term.Close()` alla fine; le `?` fatte intanto compaiono dopo.
- **Classi da scorrere**: `class Righe <Iterable[str]>` con `func str! Next()`, `func bool! Eof()` e `proc Close()` si usa in `for each str! r in Righe()`. Conta la dichiarazione, non i nomi. Il ciclo non torna all'inizio e
  non chiama mai `Close`, che serve a chi vuole finire prima. Un parametro `Iterable[str]! r` accetta anche un `generator[str!]` e un file: `for each str! riga in f` legge le righe di un file aperto.
- **`sqlite`** (database SQLite, libreria in `lib/`): `var sqlite.Connection! c := sqlite.DB("dati.db").Connect()`; `c.Exec("insert into t values (?, ?)", a, b)` (dà le righe
  cambiate); `for each Cliente! k in c.Query[Cliente]("select codice, nome from clienti where x > ?", v)`: ogni riga è un oggetto della classe scritta fra `[ ]`, che deve avere un attributo
  per ogni colonna e un `Init` senza parametri. Senza classe: `c.Query[dict[any]](sql).Next()["n"]`. I valori vanno sempre ai `?`, mai uniti alla stringa.
- **`tui`** (finestre e controlli, libreria in cpl2 sopra `term`): si deriva `tui.Window`, si aggiungono i controlli in `Init` con `Add`, si osservano i loro eventi,
  e `tui.Run(Finestra())` la mostra fino a `esc` o `Close()`. Controlli: `tui.Label(testo)`, `tui.Button(testo)` (evento `pressed()`), `tui.Field(larghezza, testo)`
  (`changed(text)`), `tui.CheckBox(testo)` (`changed(checked)`), `tui.List(righe, larghezza, altezza)` (`moved(row)`, `chosen(row)`),
  `tui.TextArea(testo, larghezza, altezza)`, un testo su più righe (`changed()`, `moved(row, col)`; `text`, `modified`, `lines`, `Insert`, `MoveTo`, `Undo`, `Find`),
  `tui.Canvas(larghezza, altezza)`, un'area con forme da scegliere e spostare con il mouse (`changed()`, `opened(shape)`, `connected(source, target)`; `shapes`, `Load`, `Insert`, `Delete`, `Selected`, `Connect`,
  `Checkpoint`, `Undo`, `Text`): le forme derivano da `tui.Shape(testo)` (`row`, `col`; si ridefiniscono `Measure` e `Draw`), le linee sono `tui.Link(da, a, testo)`, `tui.Rows([...])`,
  `tui.Columns([...])`, `tui.Frame(titolo, [...])`. Menu: `tui.MenuBar([tui.Menu("File", [salva, nil, esci])])` con `salva` un attributo `tui.MenuItem("Salva", "ctrl-s")` (evento
  `chosen()`). `tui.Message(testo)`, `tui.Confirm(testo)` dà un `bool`, `tui.Input(testo)` un `str` o `nil`, `tui.Choose(testo, ["Sì", "No"])` il numero del pulsante o `-1`. `tui.Play(finestra, ["A", "tab", "enter"], 40, 8)` prova senza terminale e dà le righe:

```cpl2
import tui

class Saluto(tui.Window)
  var tui.Field! nome := tui.Field(12)
  var tui.Button! ok := tui.Button("OK")
  proc Init()
    title := "Saluto"
    Add(tui.Columns([tui.Label("Nome"), nome]))
    Add(ok)
  end
  proc conferma() observer ok.pressed
    ? "ciao " + nome.text
    Close()
  end
end

tui.Play(Saluto(), ["A", "d", "a", "tab", "enter"], 40, 8)      -- in un programma vero: tui.Run(Saluto())
```

```output
ciao Ada
```
- Sempre disponibili: `At`, `RAt`, `Asc`, `Chr`, `Str`, `MakeDate`, `MakeDateTime`, `MakeClockTime`.
- Non ci sono lettura di una riga da tastiera, espressioni regolari, JSON.

Le firme complete, con un esempio per ogni funzione, sono in `nativi/builtin.cpl`, `nativi/math.cpl`, `nativi/file.cpl`,
`nativi/param.cpl`, `nativi/socket.cpl`, `nativi/ipc.cpl`, `nativi/zip.cpl`, `nativi/os.cpl`, `nativi/term.cpl` e `nativi/time.cpl`.

## 13. Funzioni utili da copiare

La libreria è piccola: queste si scrivono nel programma quando servono.

```cpl2
func str! unisci(array[str]! a, str! sep)
  result := ""
  for each str! s, int i in a
    result := result + iif(i > 0, sep, "") + s
  end
end

func array[str]! dividi(str! s, str! sep)
  result := []
  var str! resto := s
  var int! p := resto.At(sep)
  while p >= 0
    result.Append(resto.Left(p))
    resto := resto.Substr(p + sep.Len)
    p := resto.At(sep)
  end
  result.Append(resto)
end

? unisci(["a", "b", "c"], ", "), " ", dividi("x;y;;z", ";")
```
```output
a, b, c [x,y,,z]
```

## 14. Un programma completo

```cpl2
-- conta le parole di un testo e stampa le piu' frequenti
class voce
  var str! parola := ""
  var int! volte := 0
  proc Init(str! parola, int! volte)
    this.parola := parola
    this.volte := volte
  end
end

func bool! lettera(str! c) pure
  result := c.Upper() <> c.Lower()
end

func dict[int]! frequenze(str! t)
  result := {}
  var str! p := ""
  var str! c := ""
  for int i := 0 to t.Len
    c := t.Substr(i, 1)              -- "" dopo l'ultimo carattere
    if lettera(c)
      p := p + c.Lower()
    elseif p <> ""
      result[p] := result.Get(p, 0) + 1
      p := ""
    end
  end
end

-- le voci dalla piu' frequente; a parita', in ordine alfabetico
func array[voce]! classifica(dict[int]! d)
  result := []
  for each str! k in d.Keys()
    var int! pos := 0
    while pos < result.Len and result[pos].volte >= d[k]
      pos := pos + 1
    end
    result.Insert(pos, voce(k, d[k]))
  end
end

var array[voce]! v := classifica(frequenze("Il gatto e il cane: il gatto dorme."))
for int i := 0 to 2
  ? v[i].parola, " ", v[i].volte
end
```
```output
il 3
gatto 2
cane 1
```

## 15. Errori tipici e correzioni

`⏎` è un a capo. Il messaggio è quello che danno il compilatore o l'interprete.

| scritto | messaggio | giusto |
|---|---|---|
| `var int x = 3` | `hint: use ':=' to assign` | `var int x := 3` |
| `var x := 3` | `a declaration needs a type` | `var int x := 3` |
| `var int x := 1⏎x += 1` | `unexpected '='` | `x := x + 1` |
| `class A⏎proc p(int a)⏎end⏎end⏎class B(A)⏎proc p(str a)⏎end⏎end` | `p does not keep the signature of` | la stessa firma, o `class A not liskov` se le derivate devono restringere |
| `state f.Opened := 1` | `unexpected ':='` | `state` afferma uno stato, non lo cambia: si chiama il metodo che lo cambia |
| `class T⏎event e()⏎end⏎var T! t := T()⏎t.e()` | `event e can be emitted only by` | si emette da un metodo di `T`: `e()` |
| `if 1 == 1⏎end` | `unexpected '='` | `if 1 = 1` |
| `? 1 != 2` | `unexpected '!'` | `? 1 <> 2` |
| `if 1 = 1 then⏎end` | `unexpected name 'then'` | `if 1 = 1` |
| `if false⏎else if true⏎end` | `unexpected reserved word 'if'` | `elseif true` |
| `func int f(int x)⏎  return x⏎end` | `unexpected name 'x'` | `result := x` |
| `while true⏎  break⏎end` | `break name not found` | una condizione nel `while` |
| `func f(int x)⏎end` | `unexpected '('` | `func int f(int x)`, o `proc f(int x)` |
| `print("x")` | `print name not found` | `? "x"` |
| `? "n: " + 5` | `str + with a non str` | `? "n: ", 5`, o `"n: " + Str(5)` |
| `? not 1 = 2` | `not with a non boolean expression` | `? not (1 = 2)` |
| `? 1 is int` | `unexpected reserved word 'is'` | `? (1 is int)` |
| `var int! x⏎? x` | `x: used before being assigned` | `var int! x := 0` |
| `class C⏎  var int! n⏎end⏎C()` | `C: attribute n has no value` | `var int! n := 0`, o un valore in `Init` |
| `var int x⏎x := x + 1` | `the left operand of + is nil` | `var int x := 0` |
| `for i := 1 to 3⏎end` | `the for variable must be declared in the current context` | `for int i := 1 to 3` |
| `for each x in [1]⏎end` | `the for each variable must be declared` | `for each int x in [1]` |
| `for int i := 3 downto 1 step 1⏎end` | `the for step with downto must be negative` | `step -1`, o niente |
| `var array[int] a := []⏎a[0] := 1` | `array: index 0 out of range` | `a.Append(1)` |
| `var array[int] a := [1]⏎? a[-1]` | `array: index -1 out of range` | `a[a.Len - 1]` |
| `var array[int] a := [1]⏎? a.Len()` | `call (with interpreter) not implemented` | `a.Len` |
| `var array[int] a := [1]⏎? a = [1]` | `eq not implemented` | confronta gli elementi |
| `? [1] + [2]` | `plus not implemented` | `Append` in un ciclo |
| `func int! f(int a, int b) pure⏎  result := a - b⏎end⏎? [2, 1].Sort(f)` | `is not compatible with type Compare` | dichiarare `<Compare[int]>` dopo i parametri e tornare `-1`, `0` o `1` |
| `var str s := "abc"⏎? s[0]` | `slice not implemented` | `s.Substr(0, 1)` |
| `var dict[int] d := {}⏎? d["z"]` | `z: key not found in dict` | `d.Get("z", 0)` o `d.Has("z")` |
| `class C⏎end⏎var C c := new C()` | `unexpected name 'C'` | `C()` |
| `proc p(int x)⏎end⏎p(x = 3)` | `x name not found` | `p(x := 3)` |
| `var int test := 1` | `unexpected reserved word 'test'` | un altro nome |
| `var int x := 1⏎if true⏎  var int x := 2⏎end` | `already declared outside this block` | `x := 2`, o un altro nome |
| `var bool b := true and⏎  false` | `unexpected end of line` | l'espressione fra parentesi, o `\` dopo `and` |
| `var int a := 1 \ + 2` | `'\' must be at the end of the line` | `\` solo in fondo alla riga |
| `func int f()⏎  yield 1⏎end` | `'yield' is allowed only in a generator` | `func int f() generator` |
| `func generator[int] f()⏎  yield 1⏎end` | `'yield' is allowed only in a generator` | `func int f() generator` |
| `var int n := 0 shared⏎? n` | `'n' is shared: use it inside 'own n'` | `own n⏎  ? n⏎end` |
| `var int n := 0⏎proc p()⏎  ? n⏎end⏎(start p()).Join()` | `'n' is not shared: a thread cannot use it` | un parametro, o `shared` e `own` |
| `var any c := channel[int](1)⏎c.Send(1)⏎c.Send(2)` | `all threads are waiting` | una capienza più grande, o un thread che legge |
| `class C⏎  func any LoadAttr(str n)⏎  end⏎end` | `is a method of every instance and cannot be declared in a class` | un altro nome |
| `proc p()⏎  func int g()⏎  end⏎end` | `unexpected reserved word 'func'` | `g` a livello di modulo |

Errori che **non** danno alcun messaggio:

- `p` al posto di `p()`: non chiama niente;
- una riga che comincia con `+ b` o `- b`: è un'istruzione a sé, non la continuazione di quella sopra, se quella non finisce con `\`;
- `result := x` in mezzo a una func: non esce, le righe dopo si eseguono comunque;
- `7 / 2` quando si voleva `3`: dà `3.5`, e senza `-c` finisce anche in una variabile `int`. Per l'intero c'è `div`;
- eseguire senza `-c`: i tipi sbagliati e i contratti falsi passano, e il programma fallisce più avanti, o dà un risultato sbagliato.

## 16. Prima di consegnare il codice

1. Ogni `if`, `for`, `while`, `switch`, `try`, `func`, `proc`, `class` ha il suo `end`.
2. Nessun `return`, `break`, `continue`, `==`, `!=`, `+=`, `then`, `new`, `self`.
3. Ogni variabile, anche nella testa dei cicli, ha un tipo e un valore iniziale.
4. Le conversioni in stringa passano da `Str()`, o da `?` con le virgole.
5. Compila, esegui con `-c`, e correggi seguendo `modulo:riga`: girano anche i `test`.
