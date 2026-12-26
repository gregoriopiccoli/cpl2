# I tipi con `with` in cpl2

Un tipo con `with` è un tipo base ristretto da un **predicato**: una condizione su `this`, il valore da
controllare. `int with this > 0` è il tipo degli interi positivi, `str with this.Len > 0` quello delle
stringhe non vuote. Il manuale dei tipi (`docs/tipi in cpl2.md`, sezione 9) ne dà il riassunto; qui
c'è la descrizione completa.

Ogni esempio è un programma completo, eseguito con l'interprete: gli output e i messaggi riportati
sono quelli reali. Il nome del modulo nei messaggi è quello del file (`a`, `b`, ...); i casi d'errore
sono dentro un `try` e stampano `err.Line(), ": ", err.Message()`.

La parola `with` ha in cpl2 anche altri due usi, che qui non si trattano: il filtro di un `for each` e
di una comprensione (`for each v in a with v > 0`) e gli stati di una classe (`with aperto Aperto ...
end` nel corpo della classe, `docs/stati nelle classi.md`).

---

## 1. Dichiarare un tipo con `with`

```
type <base> with <predicato> <nome>
type <base> not with <predicato> <nome>
type <base>! with <predicato> <nome>
```

```
type int with this > 0 positivo
type int! with this > 0 positivo_obbl
type int not with this > 0 positivo2        -- uguale a positivo_obbl
type str with this.Len > 0 nonvuota
? positivo
? positivo_obbl
? positivo2
? nonvuota
```

Output:

```
int with(...)
int! with(...)
int! with(...)
str with(...)
```

- **La base** è un tipo qualsiasi: un tipo base, un contenitore, una classe, un'enum, un alias.
- **Il predicato** è un'espressione qualsiasi, valutata con `this` legato al valore. Si estende fino al
  nome, che chiude la dichiarazione.
- **`not with` e `! with`** sono sinonimi: la base rifiuta `nil` prima del predicato (sezione 4).
- **Il nome** è un alias trasparente, come ogni `type`: una costante del modulo il cui valore è il
  tipo. Si dichiara solo al livello del modulo.
- **La stampa** è `int with(...)`: il testo del predicato non è nel p-code, quindi non si può
  stampare. Il `!` sta sulla base: `int! with(...)`.

Un tipo `with` si può anche scrivere **direttamente** dove serve un tipo, senza alias: in un `var`, in
un parametro, in un attributo.

```
var int with this < 0 negativo := -2
var float with this > 0.0 f := 1
? negativo
? f
```

Output:

```
-2
1.0
```

In `var int with this < 0 negativo := -2` il nome dichiarato è `negativo`, la variabile; il tipo è
`int with this < 0`.

---

## 2. Quando gira il predicato

Il controllo è sempre in due passi: **prima la base, poi il predicato**, e il predicato gira solo se la
base accetta il valore. Quando gira dipende da dove si usa il tipo.

| dove | senza `-c` | con `-c` |
|---|---|---|
| `var T x := e`, `x := e`, `o.x := e` | non gira | gira |
| parametri, `result :=`, e di nuovo `result` alla fine della func | non gira | gira |
| elementi di un contenitore marcato (`a[i] :=`, `Append`, ...) | non gira | gira |
| `is`, `switch type`, `catch (T e)` | **gira sempre** | gira sempre |
| tipo di un parametro valore di un generico | **gira sempre** | gira sempre |
| promozione `int` -> `float` | **non gira mai** | non gira mai |

### 2.1 Le assegnazioni: solo con `-c`

Come ogni controllo di tipo sulle assegnazioni, il predicato si esegue solo con `--typecheck`/`-c`.

```
type int with this > 0 positivo
var positivo p := -3
? p
```

```
$ ./interpreter a
-3
$ ./interpreter -c a
a:2: p: value -3 is not compatible with type int with(...)
```

Il controllo si accende anche dal programma, con il built-in `typecheck(true)` (restituisce lo stato
precedente):

```
type int with this > 0 positivo
? "inizio"
var positivo p := -3
? p
? typecheck(true)
try
  p := -4
catch (error e)
  ? e.Line(), ": ", e.Message()
end
```

Output, senza `-c`:

```
inizio
-3
false
7: p: value -4 is not compatible with type int with(...)
```

### 2.2 Parametri e risultato

Parametri e `result` seguono le stesse regole (con `-c`). Il tipo si può scrivere anche direttamente
nel parametro.

```
type int! with this > 0 pos
func pos doppio(pos n)
  result := n * 2
end
func pos meno(pos n)
  result := n - 10
end
proc stampa(int with this mod 2 = 0 pari)
  ? pari, " è pari"
end
? doppio(4)
try
  ? doppio(0)
catch (error e)
  ? e.Line(), ": ", e.Message()
end
try
  ? meno(3)
catch (error e)
  ? e.Line(), ": ", e.Message()
end
stampa(4)
try
  stampa(5)
catch (error e)
  ? e.Line(), ": ", e.Message()
end
```

Output con `-c`:

```
8
13: n: value 0 is not compatible with type int! with(...)
6: result: value -7 is not compatible with type int! with(...)
4 è pari
24: pari: value 5 is not compatible with type int with(...)
```

Un errore su un parametro ha la riga della chiamata, un errore su `result` la riga
dell'assegnazione.

### 2.3 `is` e `switch type`: sempre

`is` esegue il predicato anche senza `-c`, con le regole di `is`: `nil` appartiene solo ad `any`,
quindi `(nil is positivo)` è `false` qualunque sia il predicato.

```
type int with this > 0 positivo
type str with this.Len > 0 nonvuota
? (5 is positivo), " ", (-1 is positivo), " ", (nil is positivo)
? ("" is nonvuota), " ", ("ciao" is nonvuota)
```

Output:

```
true false false
false true
```

`switch type` usa le stesse regole; vince il primo `case` che combacia, quindi l'ordine conta:

```
type int! with this > 0 pos
type int! with this < 0 neg
proc descrivi(any v)
  switch type v
  case pos
    ? v, ": positivo"
  case neg
    ? v, ": negativo"
  case int
    ? v, ": zero"
  case nil
    ? "nil"
  else
    ? v, ": altro"
  end
end
descrivi(5)
descrivi(-2)
descrivi(0)
descrivi(nil)
descrivi("x")
```

Output:

```
5: positivo
-2: negativo
0: zero
nil
x: altro
```

Con `is` un tipo `with` diventa un filtro:

```
func bool primo(int n)
  result := n >= 2
  var int d := 2
  while d * d <= n
    if n mod d = 0
      result := false
    end
    d := d + 1
  end
end
type int! with primo(this) numero_primo
? [n for each int n in [1,2,3,4,5,6,7,8,9,10,11] with (n is numero_primo)]
```

Output:

```
[2,3,5,7,11]
```

### 2.4 La promozione non lo esegue

Un `int` assegnato a un tipo che vuole un `float` diventa un `float` con e senza `-c`. Per decidere la
promozione l'interprete guarda solo la base: il predicato non gira, e quando gira (con `-c`) vede il
valore già promosso.

```
var float with (this is float) f := 1
? f
```

Output con `-c`: `1.0`.

---

## 3. Cosa vede il predicato

- **`this`** è il valore controllato, in sola lettura (`this := ...` è un errore di sintassi). Anche in
  un attributo di una classe `this` nel predicato è il valore, non l'istanza (sezione 6).
- **I nomi del modulo che dichiara il tipo**: variabili, funzioni, costanti, altri tipi.
- **Non** vede le variabili locali di chi usa il tipo, nemmeno quando il tipo è scritto dentro una
  funzione:

  ```
  proc locale()
    var int soglia := 3
    var int with this < soglia k := 1
    ? k
  end
  try
    locale()
  catch (error e)
    ? e.Line(), ": ", e.Message()
  end
  ```

  Output con `-c`: `3: soglia name not found`.

- **Il risultato** deve essere un `bool`, altrimenti è un errore:

  ```
  type int with this + 1 strano
  try
    var strano z := 5
  catch (error e)
    ? e.Line(), ": ", e.Message()
  end
  ```

  Output con `-c`: `3: with: the predicate is not a bool`.

### 3.1 Il predicato si rivaluta ogni volta

Il predicato non è valutato una volta per tutte: gira a ogni controllo, con lo stato del modulo di quel
momento. Se dipende da una variabile del modulo, lo stesso valore può essere accettato prima e
rifiutato dopo.

```
var int massimo := 100
type int! with this <= massimo limitato
var limitato x := 50
massimo := 10
? (50 is limitato)
try
  x := 50
catch (error e)
  ? e.Line(), ": ", e.Message()
end
```

Output con `-c`:

```
false
7: x: value 50 is not compatible with type int! with(...)
```

Un valore già assegnato non si ricontrolla quando il predicato cambia: `x` vale ancora 50 dopo
`massimo := 10`, finché non lo si riassegna. Il predicato può anche avere effetti collaterali (una
funzione che scrive una variabile del modulo): girano una volta per ogni controllo. Conviene evitarlo.

### 3.2 Da un altro modulo

Il predicato vede i nomi del modulo che **dichiara** il tipo, non quelli di chi lo usa:

```
-- q.cpl
var int minimo := 18
type int! with this >= minimo maggiorenne
```

```
-- g.cpl
import q
var q.maggiorenne eta := 30
? (17 is q.maggiorenne), " ", (20 is q.maggiorenne)
var int minimo := 0
? (17 is q.maggiorenne)
q.minimo := 16
? (17 is q.maggiorenne)
```

Output:

```
false true
false
true
```

Il `minimo` di `g` non conta, quello di `q` sì.

---

## 4. `nil`

Il predicato vede `nil` solo se la base lo accetta:

- **Base senza `!`** (`int with ...`): con `-c` la base accetta `nil` e il predicato gira con `this =
  nil`. Un predicato come `this > 0` fallisce allora con l'errore dell'operatore, `the left operand of >
  is nil`. Per ammettere `nil` va detto nel predicato, con `or`, che non valuta il secondo operando se
  il primo è vero:

  ```
  type int with this = nil or this > 0 positivo
  var positivo p := nil
  ? p
  p := 4
  ? p
  try
    p := -1
  catch (error e)
    ? e.Line(), ": ", e.Message()
  end
  ```

  Output con `-c`:

  ```
  nil
  4
  7: p: value -1 is not compatible with type int with(...)
  ```

- **Base con `!`** (`int! with ...`, `int not with ...`): `nil` è rifiutato dalla base, prima del
  predicato, che quindi può supporre `this` non `nil`.

  ```
  type int! with this > 0 pos
  try
    var pos q := nil
  catch (error e)
    ? e.Line(), ": ", e.Message()
  end
  ```

  Output con `-c`: `3: q: value nil is not compatible with type int! with(...)`.

- **`is`** non mette mai `nil` in un tipo `with`, con o senza `!`: `nil` appartiene solo ad `any`.

Di solito la forma con `!` è quella giusta.

---

## 5. Unioni, contenitori e sottotipi

Un tipo `with` si combina come gli altri: in un'unione, come tipo degli elementi di un contenitore,
come base di un alias.

```
type int! with this > 0 pos
type pos|str ps
var ps u := "a"
u := 3
? u
try
  u := -3
catch (error e)
  ? e.Line(), ": ", e.Message()
end
? ps
var array[pos] a := [1, 2, 3]
? a
try
  a.Append(0)
catch (error e)
  ? e.Line(), ": ", e.Message()
end
try
  a[0] := -5
catch (error e)
  ? e.Line(), ": ", e.Message()
end
? ([1, 2] is array[pos]), " ", ([1, -2] is array[pos])
```

Output con `-c`:

```
3
7: u: value -3 is not compatible with type int! with(...)|str
int! with(...)|str
[1,2,3]
15: array[int! with(...)]: value 0 is not compatible with type int! with(...)
20: array[int! with(...)]: value -5 is not compatible with type int! with(...)
true false
```

Un array letterale assegnato a un `array[pos]` viene **marcato** con quel tipo, e da lì ogni scrittura
nell'array controlla il predicato. Un array letterale (aperto) si controlla con `is` elemento per
elemento.

### 5.1 Sottotipi

Fra tipi, non fra valori, le regole sono:

- **`S with ... <= T`** se `S <= T`: il predicato restringe soltanto. Un `array[pos]` sta in un
  `array[int]`.
- **`S <= T with ...`** solo se sono **lo stesso tipo**. I predicati non si confrontano: un
  `array[int]` non sta in un `array[pos]` anche se tutti i suoi elementi sono positivi, e due tipi
  `with` scritti uguali sono due tipi diversi.

```
type int! with this > 0 pos
type int! with this > 0 p1
type int! with this > 0 p2
var array[pos] a := [1, 2, 3]
var array[int] ai := a
? ai
var array[int] bi := [4, 5]
try
  var array[pos] ap := bi
catch (error e)
  ? e.Line(), ": ", e.Message()
end
var array[p1] a1 := [1]
try
  var array[p2] a2 := a1
catch (error e)
  ? e.Line(), ": ", e.Message()
end
```

Output con `-c`:

```
[1,2,3]
9: ap: value [4,5] is not compatible with type array[int! with(...)]
15: a2: value [1] is not compatible with type array[int! with(...)]
```

Per riusare lo stesso vincolo si dichiara un alias e si usa sempre quello.

---

## 6. Nelle classi e nei generici

Un attributo o un parametro di un metodo può avere un tipo `with`. Nel predicato `this` resta il valore
controllato, anche dentro una classe; l'istanza si raggiunge solo dai metodi.

```
type int! with this >= 0 naturale
class conto
  var naturale saldo := 0
  var int with this <= 100 percentuale := 0
  proc Preleva(naturale n)
    saldo := saldo - n
  end
end
var conto c := conto()
c.saldo := 10
c.Preleva(3)
? c.saldo
try
  c.Preleva(20)
catch (error e)
  ? e.Line(), ": ", e.Message()
end
try
  c.percentuale := 200
catch (error e)
  ? e.Line(), ": ", e.Message()
end
```

Output con `-c`:

```
7
6: saldo: value -13 is not compatible with type int! with(...)
19: percentuale: value 200 is not compatible with type int with(...)
```

Il controllo è sull'attributo, cioè nella scrittura `saldo := saldo - n` (riga 6). Una condizione
sull'oggetto intero (fra due attributi) è un invariante di classe, non un tipo `with` (`docs/classi in
cpl2.md`, sezione 10).

**Generici.** Un tipo `with` può essere il tipo di un **parametro valore**: l'istanziazione esegue il
predicato sempre, anche senza `-c`.

```
type int! with this > 0 dimensione
class [T, dimensione n] vettore
  var int quanti := n
end
var vettore[int, 3] v := vettore[int, 3]()
? v.quanti
try
  var any w := vettore[int, 0]
catch (error e)
  ? e.Line(), ": ", e.Message()
end
```

Output:

```
3
8: class e.vettore: 0 is not a valid value for int! with(...) n
```

Un tipo `with` non può invece essere un **vincolo** di un parametro di tipo:

```
type int! with this > 0 pos
func [T<pos>] T id(T x)
  result := x
end
```

```
$ ./interpreter f
f:2: func f.id: a with type cannot be a constraint
```

---

## 7. `with` e `verify`

Per `verify` un tipo `with` del modulo è la sua **base più il predicato** (change with-verify). Il
predicato si valuta come fa l'interprete: con `this` uguale al valore, con i nomi del modulo, e solo
dove la base accetta il valore. Un errore dentro il predicato (per esempio `nil > 0`) fa fallire il
controllo.

- **Come ipotesi.** Un parametro `pos` all'ingresso di una funzione vale base e predicato, perché con
  `-c` l'interprete li ha controllati al legame. Lo stesso vale per una variabile del modulo `pos`
  letta in una funzione, e per il risultato `pos` di una chiamata che `verify` risolve; in questi due
  casi solo se il predicato non legge variabili del modulo e non chiama niente (il valore è stato
  controllato prima, e quelle variabili possono essere cambiate da allora).
- **Come obbligo.** Ogni scrittura in uno slot `pos` (una `var`, un'assegnazione, un argomento, `result
  :=`) è l'obbligo `type of x` su base e predicato.
- `is` e `switch type` con un tipo `with` si decidono allo stesso modo.

```
type int! with this > 0 pos
func int! dimezza(pos n)
  result := n div 2
  assert result >= 0
end

proc usa(int! k)
  ? dimezza(k)
end
```

```
$ ./verify --all h
h:3: overflow proved
h:4: assert proved
h:8: type of n refuted
  found int, expected int! with(...)
  counterexample: k = 0
verify: 2 proved, 1 refuted, 0 not proved
```

Dentro `dimezza` il parametro è un `int!` positivo, quindi l'`assert` è dimostrato. In `usa` l'argomento
`k` può essere `0`: con `-c` l'interprete si ferma con `h:8: n: value 0 is not compatible with type int!
with(...)`.

Un predicato che legge una variabile del modulo la legge nel momento del controllo: all'ingresso di una
funzione è un valore qualunque del suo tipo.

```
var int lim := 5
type int! with this < lim sotto
proc p(sotto s)
  assert s < 5
end
```

```
$ ./verify h2
h2:4: assert refuted
  counterexample: s = 5, lim = 6
verify: 0 proved, 1 refuted, 0 not proved
```

Restano sconosciuti, come prima: un tipo `with` dentro un'unione o un contenitore (`pos|str`,
`array[pos]`), gli attributi di tipo `with`, i tipi `with` di altri moduli e quelli negli argomenti di
un generico. Un predicato che legge un nome locale della funzione (l'interprete si ferma con `name not
found`, perché il predicato non vede il frame) è per `verify` solo `not proved`.

---

## 8. Cosa non c'è ancora

- **Ricorsione:** non c'è nessuna guardia. Un predicato che usa il suo stesso tipo (anche attraverso
  una funzione) ricorre senza fine.
- **Variabili locali:** il predicato non vede le variabili di chi usa il tipo, solo i nomi del modulo
  che lo dichiara.
- **Stampa:** il testo del predicato non è nel p-code, quindi il tipo si stampa `int with(...)` e i
  messaggi non dicono quale condizione è fallita.
- **Confronto fra predicati:** due tipi `with` scritti uguali sono diversi; un tipo `with` non è mai un
  supertipo di un altro tipo.
- **Vincoli dei generici:** un tipo `with` non può essere un vincolo (`T<pos>`).
- **Purezza:** un predicato non è controllato come contesto puro: può chiamare funzioni non pure e
  avere effetti collaterali, anche quando il controllo avviene dentro una func `pure`.
- **`verify`:** i tipi `with` dentro un'unione o un contenitore, quelli degli attributi, di altri moduli
  e negli argomenti di un generico restano sconosciuti (sezione 7); lì, per una condizione da
  dimostrare, si usa un `pre`.
- **Restringimento:** dopo `if (x is pos)` o in un `case pos` di `switch type` la variabile non cambia
  tipo.
