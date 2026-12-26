# Leggi e test in cpl2

Una **legge** è una proprietà con nome che una funzione o una classe deve rispettare, scritta nel
sorgente accanto al suo soggetto: "la distanza è simmetrica", "dopo `Push(v)` la cima è `v`". Una
funzione astratta non ha un corpo da controllare, ma ha delle leggi, e ogni implementazione le deve
rispettare. L'istruzione **`test`** esegue le leggi di un'implementazione su dei campioni, oppure
controlla un esempio (`test somma(1, 2) = 3`).

Leggi e test non cambiano l'esecuzione normale: girano solo con l'opzione `--laws`/`-l`
dell'interprete.

Ogni esempio è stato eseguito: gli output e i messaggi riportati sono quelli reali. Nei messaggi `m`
sta per il nome del modulo.

---

## 1. Panoramica

| costrutto | dove | significato |
|---|---|---|
| `law <s>.<nome>(<parametri>) <espressione>` | a livello di modulo | una legge del soggetto `s`: l'espressione deve valere `true` |
| `law <s>.<nome>(<parametri>)` ... `post` ... `end` | a livello di modulo | una legge con un corpo: i `post` devono valere alla fine |
| `func ... <f>` | dopo i parametri di una func o proc | la funzione implementa l'astratta `f` |
| `test <f> for each [<campioni>]` | a livello di modulo | esegue le leggi del soggetto di `f` su tutte le combinazioni dei campioni |
| `test <f>(<argomenti>) = <valore>` | a livello di modulo | un esempio: la chiamata deve valere il valore |
| `test <f>(<argomenti>)` | a livello di modulo | un esempio: la chiamata non deve sollevare errori |
| `./interpreter -l prog` | command line | esegue il programma e i suoi `test` |

`law` e `test` sono parole riservate.

---

## 2. Un esempio

```
class punto
  var int x := 0
  var int y := 0
end
func punto P(int a, int b)
  result := punto()
  result.x := a
  result.y := b
end
func int Abs(int v) pure
  result := iif(v < 0, -v, v)
end

func int distanza(punto p, punto q) pure abstract
law distanza.simmetria(punto p, punto q) distanza(p, q) = distanza(q, p)
law distanza.zero(punto p) distanza(p, p) = 0

func int manhattan(punto p, punto q) <distanza> pure
  result := Abs(p.x - q.x) + Abs(p.y - q.y)
end
func int sbagliata(punto p, punto q) <distanza> pure
  result := p.x - q.x
end

? manhattan(P(0, 0), P(3, 4))
test manhattan for each [P(0, 0), P(3, 4), P(-1, 2)]
test sbagliata for each [P(0, 0), P(3, 4)]
test manhattan(P(0, 0), P(3, 4)) = 7
test manhattan(P(0, 0), P(3, 4)) = 5
```

Senza opzioni il programma stampa `7` ed esce con 0: i `test` sono saltati. Con `-l`:

```
$ ./interpreter -l m
7
m:27: law distanza.simmetria failed for sbagliata: p = <instance of m.punto>, q = <instance of m.punto>
m:27: law distanza.simmetria failed for sbagliata: p = <instance of m.punto>, q = <instance of m.punto>
m:29: test manhattan failed: expected 5, got 7
test: 2 passed, 2 failed
```

e il codice di uscita è 1. Lo standard output resta quello del programma; i messaggi dei test e il
riepilogo vanno su stderr.

---

## 3. Le leggi

```
law <soggetto>.<nome>(<parametri>) <espressione>
```

- Il **soggetto** è una func, una proc o una classe **dichiarata dal modulo** che contiene la legge,
  prima o dopo la legge. Altrimenti è un errore di compilazione: `law k.positivo: 'k' is not a func,
  proc or class of this module`. Un soggetto di un altro modulo (`law geo.d.s(...)`) è un errore di
  sintassi.
- Il **nome completo** è `<soggetto>.<nome>`, e compare nei messaggi. Due leggi con lo stesso nome
  completo: `law f.p is already declared`.
- I **parametri** si scrivono come quelli di una func (tipo e nome), ma senza `@`, `...`, `*` e senza
  default: `a law parameter cannot be by reference, variadic or have a default`. Un parametro non può
  chiamarsi come il soggetto (`law f.u: a parameter cannot be named like the subject`).
- Dentro la legge il **nome del soggetto è l'implementazione sotto esame**: nella legge di `distanza`,
  `distanza(p, q)` chiama `manhattan` quando il test è su `manhattan`. Gli altri nomi sono quelli del
  modulo.
- Una legge **non gira** nell'esecuzione normale: si esegue solo dentro un `test` con `-l`.

### 3.1 La forma a una riga è pura

L'espressione di una legge a una riga segue le regole del corpo di una funzione `pure` (vedi
`docs/contratti in cpl2.md`, sezione 5.1): niente letture di variabili del modulo, niente
assegnazioni, e ogni funzione chiamata deve essere pura.

```
var int k := 1
law f.r(int a) f(a) > k      -- errore di compilazione: 'k' is a module variable: a pure func cannot read it
```

Se l'implementazione testata non è pura, la chiamata fallisce con `<f> is not pure` e la legge
fallisce. Un'espressione che non vale un bool fa fallire la legge con `the condition is not a bool:
<valore>`.

### 3.2 La forma con corpo

Una legge può avere un corpo di istruzioni, con uno o più `post` in fondo, chiuso da `end`:

```
law Pila.push_top(Pila p, int v)
  p.Push(v)
  post p.Top() = v
  post not p.Empty()
end
```

Il corpo non è puro: può modificare i parametri, dichiarare variabili, chiamare procedure. Le
condizioni dei `post` sono contesti puri, come in ogni contratto. La legge vale quando il corpo arriva
in fondo e ogni `post` è vero; un `post` falso, o un errore nel corpo, la fa fallire. Una legge con
corpo e senza `post` è `law Pila.solo needs at least one post`.

Serve la forma con corpo anche per **costruire** un'istanza: costruire una classe con inizializzatori
degli attributi (o con un `Init` non puro) non è puro, quindi `law Pila.vuota() Pila().Empty()`
fallisce con `Pila is not pure`. Si scrive:

```
law Pila.vuota()
  var Pila p := Pila()
  post p.Empty()
end
```

---

### 3.3 Le leggi di una generica

Il soggetto può essere una func o proc **generica**. La legge ha i suoi parametri di tipo, prima del nome come nelle func, uno per
ogni parametro del soggetto e nello stesso ordine. Quando si prova una funzione che dichiara `<cmp[int]>`, nella legge `T` è `int`:

```cpl2
func [T] int! cmp(T a, T b) pure abstract
law [T] cmp.opposti(T a, T b) cmp(a, b) = -cmp(b, a)
func int! lungo(int a, int b) <cmp[int]> pure
  result := iif(a < b, -1, iif(a > b, 1, 0))
end
func int! rotto(int a, int b) <cmp[int]> pure
  result := iif(a > b, 1, 0)
end
test lungo for each [1, 2, 3]
test rotto for each [1, 2]
```

Con `--laws`:

```
m:10: law cmp.opposti failed for rotto: a = 1, b = 2
m:10: law cmp.opposti failed for rotto: a = 2, b = 1
test: 1 passed, 1 failed
```

- Una legge senza `[T]` vale per ogni istanziazione.
- Errori di compilazione: `law g.x takes 2 type parameters, 'g' takes 1`, e `law f.x: 'f' is not a generic func or proc`, anche
  per una classe generica, le cui leggi scrivono gli argomenti (sezione 5.1).
- Si prova un'implementazione, o un'istanziazione (`var any c := max[int]` e poi `test c for each [...]`), non la generica stessa.

**`Compare`**, il confronto di `array.Sort` (`docs/tipi in cpl2.md` sezione 5), è un'astratta generica predefinita con tre leggi:

```
func [T] int! Compare(T a, T b) pure abstract
law [T] Compare.valori(T a, T b) -1 <= Compare(a, b) <= 1
law [T] Compare.opposti(T a, T b) Compare(a, b) = -Compare(b, a)
law [T] Compare.transitiva(T a, T b, T c) (Compare(a, b) <= 0 and Compare(b, c) <= 0) implies Compare(a, c) <= 0
```

Ogni funzione che dichiara `<Compare[X]>` si prova quindi senza scrivere leggi. Conviene mettere fra i campioni anche valori uguali e,
se il tipo lo ammette, `nil`.

## 4. `<f>`: una funzione implementa un'astratta

Come una classe dichiara la conformità con `<I>`, una func o proc dichiara l'astratta che implementa:

```
func int distanza(punto p, punto q) pure abstract
func int manhattan(punto p, punto q) <distanza> pure
  result := Abs(p.x - q.x) + Abs(p.y - q.y)
end
```

Il controllo si fa **una volta, alla dichiarazione** (errore a runtime sulla riga della firma):

| caso | errore |
|---|---|
| `f` non è una func o proc astratta | `func m.h: m.g is not an abstract func or proc` |
| la firma non è un sottotipo di quella dell'astratta | `func m.d1: its signature does not fit m.distanza` |
| l'astratta è `pure` e l'implementazione no | `func m.d2: m.distanza is pure, so its implementation must be pure` |

La firma segue le regole del sottotipo fra firme (`docs/tipi in cpl2.md`): parametri controvarianti,
risultato covariante, una func al posto di una proc, parametri in più con un default. L'implementazione
si chiama come qualunque funzione.

### 4.1 L'astratta come tipo

Un'astratta è anche un **tipo nominale**: contiene le funzioni che la dichiarano con `<f>` (anche
attraverso un'altra astratta che la implementa), non quelle che hanno soltanto la firma giusta.

```
func int t1(int i) abstract
func int t2(int i) <t1>
  result := i + i
end
func int t4(int i)            -- stessa firma, ma non dichiara <t1>
  result := 0
end
func int applica(int i, t1 f)
  result := f(i)
end
? (t2 is t1), " ", (t4 is t1)     -- true false
? applica(1, t2)                  -- 2
? applica(1, t4)                  -- con -c: errore
```

```
$ ./interpreter -c m
true false
2
m:13: f: value <func int m.t4(int i) -- pcode> is not compatible with type <func int m.t1(int i) -- pcode>
```

Come ogni tipo di parametro o di variabile, si controlla solo con `--typecheck`/`-c`: senza,
`applica(1, t4)` gira e vale `0`. `is` e `switch type` lo controllano sempre. Un metodo legato a
un'istanza non è mai nel tipo (`<f>` vale per le func e proc del modulo). `verify` lo controlla per
le astratte del modulo (`type of f`: `applica(1, t4)` è `refuted`, `docs/verify in cpl2.md` 3.1) e sa
che chiamare un valore di tipo `t1` dà un risultato del tipo del risultato di `t1` (non `nil` se il
tipo lo esclude: con `-c` un'implementazione `int!` che non assegna `result` si ferma alla fine).

---

## 5. L'istruzione `test`

### 5.1 Le leggi: `test <f> for each [...]`

```
test manhattan for each [P(0, 0), P(3, 4), P(-1, 2)]
```

- Le leggi eseguite sono quelle del **soggetto** di `f`: delle astratte che `f` implementa (`<a>` su
  una func, proc o classe), altrimenti quelle di `f` stessa: le leggi proprie di una classe che
  dichiara `<Pila>` non girano nei suoi test. Un soggetto senza leggi è un fallimento: `test dividi:
  no laws`.
- `f` è un nome o un nome qualificato (`test geo.manhattan for each [...]`).
- Ogni parametro di una legge prende i **campioni del suo tipo**, con le regole di `is`, e la legge
  gira su **tutte le combinazioni**: con `[P(0,0), P(3,4), P(-1,2)]` la simmetria (due parametri
  `punto`) gira 9 volte, `zero` 3.
- I campioni si **rivalutano in ogni caso**: una legge che modifica un parametro (`p.Push(v)`) non
  cambia i casi seguenti. Una prima valutazione serve a sapere i tipi.
- Una legge con un parametro che nessun campione riempie è **saltata**:

  ```
  test somma for each ["a"]
  ```
  ```
  s:7: law somma.commutativa skipped: no sample of type int for a
  s:7: law somma.zero skipped: no sample of type int for a
  ```

  e il riepilogo conta le leggi saltate. Un test in cui ogni legge è saltata conta come passato.

Con una classe, i campioni costruiscono l'implementazione e la legge la riceve per tipo:

```
test ListaPila for each [ListaPila(), 0, 7]
```

`push_top(Pila p, int v)` gira su 2 casi: `p` è un `ListaPila` nuovo ogni volta, `v` è `0` e poi `7`.
`vuota()`, senza parametri, gira una volta.

Il soggetto può essere una **classe generica**. Nella legge il suo nome è la classe da istanziare, con gli argomenti che la legge scrive:

```cpl2
class [int dim] zeri
  var array[int]! v := []
  proc Init()
    for int i := 1 to dim
      v.Append(0)
    end
  end
end
law zeri.lunghezza(int! n)
  var zeri[3] z := zeri[3]()
  post z.v.Len = 3
end
test zeri for each [1]
```

Con `--laws` stampa `test: 1 passed, 0 failed`. La legge prova solo `zeri[3]`, non ogni `dim`.

### 5.2 Gli esempi

```
test somma(1, 2) = 3
test somma(1, 2)
```

La prima forma chiama `f` con gli argomenti (solo posizionali) e confronta il risultato con `=`; la
seconda passa se la chiamata non solleva errori. Un risultato diverso è `test somma failed: expected 4,
got 3`; un errore è `test dividi failed: integer division by zero`.

### 5.3 I fallimenti

Un caso di una legge fallisce quando vale `false`, quando un suo `post` è falso o quando solleva un
errore. Il messaggio dà il modulo e la riga del `test`, la legge, l'implementazione e il valore di ogni
parametro; sotto, rientrato, il messaggio dell'errore quando c'è:

```
p:40: law Pila.push_top failed for Rotta: p = <instance of p.Rotta>, v = 7
  post failed
```

Un fallimento non ferma gli altri casi né gli altri test. Un campione che solleva un errore fa fallire
il test (`test somma failed: integer division by zero`). Un'istanza si stampa `<instance of m.C>`: le
classi non hanno ancora una stampa propria.

---

## 6. L'opzione `--laws`/`-l`

```sh
./interpreter -l prog          # l'opzione va prima del programma
./interpreter -c prog          # con il controllo dei tipi: -c (--check) accende anche i test
```

- Il programma principale gira **come senza l'opzione**; ogni `test` gira **nel punto in cui è
  scritto**, quindi vede i nomi del modulo come sono in quel momento.
- I `test` dei **moduli importati** sono saltati: si testano eseguendo il modulo come programma.
- Alla fine, se almeno un `test` è girato, su stderr: `test: <p> passed, <f> failed`, con `, <s>
  skipped` quando una legge è stata saltata. Il codice di uscita è 1 se almeno un test è fallito,
  altrimenti quello dell'esecuzione normale.
- Accende anche i contratti (`--contracts`): il corpo di una legge è fatto di `post`.
- Si combina con `--typecheck`, `--jit`, `--gc`; con `-b` o `-i` è un errore di command line (`-l and -b cannot
  be combined`). Con `-c -b` e `-c -i` i test non girano.
- `runtest` esegue i test completi con `--check`: un `test` che fallisce fa fallire la fixture.

Senza `-l` né `-c` un `test` non valuta niente: né la funzione, né i campioni, né gli argomenti.

---

## 7. `verify`

`verify` accetta leggi, test e `<f>`: un `test` si salta come senza `--laws` (nessun obbligo), il corpo
di una legge non è un'unità da verificare, e `<f>` controlla solo la dichiarazione. Le **leggi a una
riga** delle func e delle astratte `pure` con risultato `int`/`bool` sono **ipotesi** per le
dimostrazioni: un obbligo che vale solo grazie a loro è `proved assuming laws` (`docs/verify in
cpl2.md` 5.6):

```
func int distanza(int a, int b) pure abstract
law distanza.simmetria(int a, int b) distanza(a, b) = distanza(b, a)

proc p(distanza d, int! x, int! y)
  assert d(x, y) = d(y, x)       -- m:5: assert proved assuming laws
end
```

`verify` non le dimostra: le prende per vere, e `-l` le prova sui campioni.

---

## 8. Cosa non c'è ancora

- Le leggi **con il corpo** come ipotesi in `verify` (solo quelle a una riga lo sono), e la verifica
  statica che un'implementazione rispetti le leggi.
- **Una stampa propria delle istanze** nei messaggi: un caso che fallisce mostra `p = <instance of
  m.point>`. (L'uguaglianza fra istanze c'è: una legge come `distanza(p, q) = 0 implies p = q` usa il
  metodo speciale `Eq` della classe, `docs/classi in cpl2.md` sezione 1.5.)
- **Campioni generati**: i campioni si scrivono a mano; niente generatori casuali né riduzione del caso
  che fallisce. Le combinazioni crescono come il prodotto dei candidati: con molti parametri e
  campioni il numero di casi esplode.
- Esempi con argomenti per nome, `@v` o spread.
- Un metodo legato a un'istanza non sta mai nel tipo di un'astratta, nemmeno se dichiara `<f>` (sezione
  4.1); nei messaggi quel tipo si stampa come la funzione (`<func int m.t1(int i) -- pcode>`).
- `test max for each [...]` su una func generica senza argomenti di tipo, leggi di metodi, e leggi ereditate da una
  classe base (contano solo le classi in `<a>`).
- Costruire un'istanza in una legge a una riga (vedi 3.2): la costruzione è pura solo senza
  inizializzatori e con un `Init` puro.
- Nella sessione interattiva (`-i`) il compilatore non vede i pezzi precedenti, quindi non controlla il
  soggetto di una legge; e `-l` non si combina con `-i`.
- `invariant` di classe e di ciclo è un'altra cosa (un predicato che vale sempre, controllato a ogni
  confine: `docs/contratti in cpl2.md` sezione 4.1, `docs/classi in cpl2.md` sezione 10); una legge
  non diventa un invariante.
