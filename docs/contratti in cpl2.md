# I contratti in cpl2

Un **contratto** dice che cosa una parte del programma si aspetta e che cosa garantisce. In cpl2 ha due
usi:

- a **runtime** ogni contratto è un controllo: una condizione falsa ferma il programma con un errore
  sulla riga del contratto;
- **staticamente** `./cpl2-verify` prova a dimostrare, senza eseguire niente, che i contratti valgono sempre,
  e se non valgono trova un controesempio (sezione 9).

Ogni esempio è stato eseguito: gli output e i messaggi riportati sono quelli reali. Nei messaggi `m`
sta per il nome del modulo.

---

## 1. Panoramica

| costrutto | dove | significato |
|---|---|---|
| `pre <cond> [: <msg>]` | in testa al corpo di una func, proc, metodo o blocco `begin` | precondizione: vera all'ingresso |
| `post <cond> [: <msg>]` | in testa o in fondo al corpo | postcondizione: vera all'uscita |
| `A >> B` | in fondo alla riga della firma o del `begin` | forma breve di `pre A` e `post B` |
| `old.x` | solo dentro un `post` | il valore di `x` all'ingresso |
| `result` | in una func | il risultato, leggibile (anche nei `post`) |
| `assert <cond> [: <msg>]` | ovunque ci sia un'istruzione | un fatto che deve valere qui; `verify` lo deve dimostrare |
| `assume <cond> [: <msg>]` | ovunque ci sia un'istruzione | un fatto che si dà per vero; `verify` lo usa come ipotesi |
| `begin ["etichetta"] ... end` | ovunque ci sia un'istruzione | un blocco con i suoi `pre`/`post` |
| `invariant <cond> [: <msg>]` | in testa al corpo di un ciclo | vero ogni volta che si valuta la condizione del ciclo (sezione 4.1) |
| `invariant <cond> [: <msg>]` | nel corpo di una classe | vero fra una chiamata e l'altra (`docs/classi in cpl2.md`, sezione 10) |

Nelle condizioni si possono usare `implies`, i confronti concatenati (`0 <= i < n`) e i quantificatori
`all`/`exists` (sezione 7).

**Quando si controllano.** L'interprete valuta i contratti solo se glielo si chiede, come i tipi e i test:

| comando | tipi | contratti | test |
|---|---|---|---|
| `./cpl2 m` | no | no | no |
| `./cpl2 --typecheck m` | sì | no | no |
| `./cpl2 --contracts m` | no | sì | no |
| `./cpl2 -l m` (`--laws`) | no | sì | sì |
| `./cpl2 -c m` (`--check`) | sì | sì | sì |

Si prova il programma con `-c`, che controlla tutto, e lo si usa senza: a contratti spenti le condizioni **non si valutano**, e il
programma va veloce come se non ci fossero. Un `assert` falso allora passa in silenzio. Le condizioni chiamano solo func pure, quindi un
programma corretto dà la stessa uscita nei due modi; non lo fa uno che conta di prendere con `catch` l'errore di un contratto: per
una condizione che deve valere sempre, come il controllo di un dato letto da un file, si usa `if` con `raise`.

- Sono contratti `pre`, `post` (anche ereditati, sezione 8.1), la freccia, `assert`, `assume`, `invariant`, i blocchi `begin`, `state` e gli
  stati delle classi (`docs/classi in cpl2.md` 9).
- Gli errori delle operazioni (un indice fuori range, `nil` in una somma, un trabocco, la divisione per zero) ci sono sempre.
- Un `.pcd` compilato prima che ci fosse l'opzione controlla sempre i suoi contratti: basta ricompilarlo.
- Il corpo di una func `native auto` tradotta in C++ controlla sempre tipi e contratti; i `pre` e i `post` della sua firma, quando la
  chiama cpl2, seguono l'opzione.

Tutti gli errori di contratto mostrati in questo manuale si vedono con `-c` o `--contracts`.

---

## 2. `pre`: precondizioni

```
func int! massimo(array[int!]! a)
  pre a.Len > 0 : "array vuoto"
  result := a[0]
  for each int! v in a
    if v > result
      result := v
    end
  end
end
? massimo([3, 9, 2])     -- 9
? massimo([])            -- errore: 2: pre: array vuoto
```

- Un `pre` si controlla **all'ingresso**, dopo il legame dei parametri e prima di qualunque altra
  istruzione del corpo.
- Messaggio: senza testo è `pre failed`; con `: <msg>` è `pre: <msg>`, dove `<msg>` è un'espressione
  qualunque, stampata. L'errore è sulla riga del `pre`.
- Più `pre` si controllano nell'ordine del testo.
- **Posizione:** `pre` sta solo **in testa** al corpo, prima di ogni altra istruzione e in qualunque
  ordine con i `post`; righe vuote e commenti sono ammessi. Altrove è un errore di compilazione:

  ```
  proc q()
    ? 1
    pre true        -- 'pre' must be at the start of a func, proc, method or begin block
  end
  ```

- `require` ed `ensure` non sono parole del linguaggio: sono nomi normali.

---

## 3. `post`: postcondizioni

```
func int sbagliata(int! n)
  post result > n : "deve crescere"
  result := n
end
? sbagliata(1)          -- errore: 2: post: deve crescere
```

- Un `post` si controlla **all'uscita**, dopo l'ultima istruzione del corpo. Il compilatore lo sposta
  in fondo: per questo in testa può nominare variabili del corpo, che vede con i **valori finali**:

  ```
  proc locali()
    post k = 2
    var int k := 1
    k := k + 1
  end
  ```

- **Unico punto di uscita.** In cpl2 un corpo finisce solo arrivando alla fine o con un'eccezione:
  `return` e `break` non esistono, per scelta. Quindi un `post` si controlla sempre, una volta sola,
  nell'unico punto di uscita. Un'uscita per eccezione salta i `post`: la funzione non ha garantito
  niente.
- **In testa o in fondo.** Un `post` si può scrivere anche **alla fine** del corpo, subito prima
  dell'`end`: dopo un `post` in fondo possono venire solo altri `post`. Il significato è lo stesso. Un
  `post` altrove (in un `if`, in un ciclo, al livello del modulo, o seguito da altre istruzioni) è
  l'errore di compilazione `'post' must be at the start or at the end of a func, proc, method or begin
  block`.

  ```
  func int h(int x)
    pre x > 0
    result := x
    post result > 0
  end
  ```

- Messaggi: `post failed` o `post: <msg>`, sulla riga del `post`.

### 3.1 `result`

In una func `result` si **legge** oltre che assegnare, nel corpo e nei `post`:

- prima della prima assegnazione vale `nil`;
- letto fuori da una func è l'errore `result: not inside a func`.

```
func int somma(int n)
  result := 0
  for int i := 1 to n
    result := result + i
  end
end
```

### 3.2 `old.x`: il valore all'ingresso

Dentro un `post`, `old.x` è il valore che `x` aveva **all'ingresso** nella funzione:

```
var int contatore := 0
proc incr()
  post contatore = old.contatore + 1
  contatore := contatore + 1
end

class Conto
  var int saldo := 0
  proc deposita(int importo)
    pre importo > 0 : "importo non positivo"
    post saldo = old.saldo + importo
    saldo := saldo + importo
  end
end
```

- **Cosa si può nominare.** `x` può essere un parametro (anche per riferimento: si salva il valore
  della variabile del chiamante), un nome del modulo o un attributo dell'istanza in un metodo. Non le
  variabili locali del corpo, che all'ingresso non esistono ancora.
- **Dove.** `old` fuori da un `post` è un errore di compilazione: `'old' can only be used in a post
  condition`.
- **Costo.** Il valore si salva solo per le variabili che un `post` nomina con `old`.
- **Si salva il valore, non una copia del contenuto.** Per un array modificato sul posto, `old.a` e `a`
  sono **lo stesso oggetto**:

  ```
  proc aggiungi(array[int]@ a)
    post a.Len = old.a.Len      -- vero! old.a e' lo stesso array, gia' allungato
    a.Append(1)
  end
  ```

  Per confrontare la lunghezza, o un altro valore, si deve salvare quel valore. Un `old` che fotografi
  il contenuto è previsto ma non c'è ancora.

### 3.3 La freccia: `A >> B`

In fondo alla riga della firma di una func, proc o metodo (dopo i parametri e i modificatori come
`local` e `pure`), o della riga di un `begin`, `A >> B` vale come `pre A` più `post B`. `A >>` è solo il
`pre`, `>> B` solo il `post`:

```
func int assoluto(int x) >> result >= 0
  result := x
end
? assoluto(-1)          -- errore: 1: post: result >= 0

class File
  ...
  proc Chiudi() Aperto >> Chiuso
  func bool Apri(str nome) >> iif(result, Aperto, Chiuso)
end
```

- Serve soprattutto per le **transizioni di stato** (`docs/classi in cpl2.md`, sezione 9), ma `A` e
  `B` sono espressioni qualunque.
- Il messaggio d'errore è il **testo della condizione**: `pre: n >= 0`, `post: result >= 0`. Una
  condizione scritta su più righe dà `pre failed` / `post failed`. Se la firma è lunga, un `\` in
  fondo alla riga porta la freccia sulla successiva senza perdere il testo:
  `func int f(int n) \` e sotto `n >= 0 >> result >= 0`.
- `A` si controlla prima dei `pre` del corpo, `B` prima dei `post`. `old` in `A` è un errore, come in
  ogni `pre`.
- `>>` non è un operatore: `1 >> 2` è un errore di sintassi. Dopo `begin` una stringa è sempre
  l'etichetta, quindi un `A` che comincia con una stringa va fra parentesi.
- Con il corpo separato (`docs/parametri in cpl2.md`, sezione 2.5) la freccia sta nella dichiarazione,
  prima di `...`; i `pre` e i `post` scritti per esteso stanno nel corpo.

---

## 4. `assert` e `assume`

```
var int k := 5
assert 0 <= k < 10
assert k > 0 : "k deve essere positivo"
assume k < 1000
```

- A runtime si comportano **allo stesso modo**: niente se la condizione è vera, altrimenti un errore.
  I messaggi sono `assert failed` / `assert: <msg>` e `assume failed` / `assume: <msg>`.
- **La differenza è per `verify`:**
  - `assert` è un **obbligo**: `verify` deve dimostrare che la condizione vale sempre in quel punto;
  - `assume` è un'**ipotesi**: `verify` la dà per vera e la usa per dimostrare il resto. Serve a dire
    al verificatore ciò che non può sapere da solo, come i limiti di un dato letto da fuori. Da usare
    con prudenza: un `assume` falso rende "dimostrato" quello che segue.
- Sono istruzioni, non chiamate: `assert(c, "m")` è un errore di sintassi.
- Per dire che un oggetto è in uno stato c'è `state f.Opened`, che si comporta come un `assert` ma con un messaggio più
  chiaro (`state: f is not in state file.File.Opened`): `docs/stati nelle classi.md` 7.1.
  Anche `state` accetta un messaggio: `state f.Opened : "apri prima il file"`.

### 4.1 Invarianti di ciclo: `invariant`

Un invariante di ciclo si scrive **in testa al corpo** di `while`, `for`, `for each` o `repeat`, dopo
la riga del ciclo e prima di ogni altra istruzione (righe vuote e commenti ammessi, più invarianti di
seguito):

```
var int s := 0
for int i := 1 to 4
  invariant s = (i - 1) * i div 2
  s := s + i
end
? s

var int k := 0
while k < 5
  invariant k <= 3 : "troppo"
  k := k + 1
end
```

```
10
m:10: invariant: troppo
```

- Si controlla **ogni volta che si valuta la condizione del ciclo**, subito prima: per `while` prima
  della condizione, per `for` prima del confronto con il limite, per `for each` prima di passare
  all'elemento seguente, per `repeat` prima di `until`. Quindi vale all'ingresso (per `repeat` dopo il
  primo giro), dopo ogni giro e all'uscita, anche quella di un `for each ... until`: nel `for` qui sopra si valuta cinque volte, l'ultima con
  `i = 5`.
- I messaggi sono `invariant failed` / `invariant: <msg>`, sulla riga dell'invariante; una condizione
  che non è un bool è `invariant: the condition is not a bool: <valore>`.
- Vede i nomi visibili alla testa del ciclo, compresa la variabile dichiarata nella testa di un
  `for`/`for each`, ma non le variabili dichiarate nel corpo. In un `for each` alla prima valutazione
  la variabile non ha ancora un elemento: dichiarata nella testa vale `nil` (`invariant v = nil or v >
  0`).
- Altrove (dopo un'altra istruzione del corpo, nel corpo di una func, a livello di modulo, in un `if`)
  è l'errore di compilazione `'invariant' must be at the start of a loop body or in a class body`.
- Per `verify` un invariante è un obbligo all'ingresso e alla fine di ogni giro, e un'ipotesi in testa
  al ciclo: è il modo di dimostrare un `post` che dipende da un ciclo (sezione 9.4).

---

## 5. Regole comuni alle condizioni

- **Bool.** La condizione deve valere `true` o `false`: un altro valore è l'errore `<costrutto>: the
  condition is not a bool` (`assert`, `assume`, `pre`, `post`; per `invariant` segue il valore).
- **Messaggio.** Il messaggio dopo `:` si calcola **sempre**, anche quando la condizione è vera.
  Conviene quindi un'espressione senza effetti e poco costosa.
- **Righe.** Gli errori sono sulla riga del contratto, non su quella della chiamata. Per un `pre`
  fallito la chiamata responsabile non è indicata, perché non ci sono stack trace; `verify` invece
  segnala `pre of f` proprio sulla riga della chiamata.
- **Solo funzioni pure.** Le condizioni (e i messaggi) di `pre`, `post`, `assert`, `assume` e
  `invariant` possono chiamare solo funzioni **pure** (sezione 5.1): una chiamata a una funzione che
  non lo è è l'errore a runtime `f is not pure`, sulla riga del contratto. Così un contratto non cambia il comportamento del
  programma. I built-in sono puri, tranne `typecheck` e le funzioni dei moduli `time`, `file`, `socket` e `ipc`
  e il metodo `StoreAttr` delle istanze.

### 5.1 Funzioni pure: `pure`

`pure` dopo i parametri (dove va `local`; si possono scrivere tutti e due, in qualunque ordine)
dichiara una func, una proc o un metodo **puro**:

```
const int K := 2
var int c := 0
func int doppio(int x) pure
  result := x * K            -- una costante del modulo si legge
end
func int sbagliata(int x) pure
  result := x + c            -- 'c' is a module variable: a pure func cannot read it
end
```

Nel corpo di una funzione pura il compilatore controlla:

| cosa | errore di compilazione |
|---|---|
| leggere una variabile del modulo | `'x' is a module variable: a pure func cannot read it` |
| assegnare un nome che non è locale (anche `this.x :=`) | `'x' cannot be assigned in a pure func` |
| un parametro per riferimento | `a pure func cannot have reference parameters` |
| passare `@v` | `'@v' cannot be passed in a pure func` |
| `?`, `thismodule` | errore di compilazione |

Un nome preso con `from` (una copia, costante solo se lo era nel suo modulo) o non ancora dichiarato
dal modulo si controlla a runtime, alla lettura, con lo stesso messaggio. Le chiamate nel corpo devono
andare a funzioni pure: è il controllo a runtime `f is not pure`. In un
metodo puro `this` si legge ma non si scrive. Un metodo puro si ridefinisce solo con un metodo puro.

Leggere una costante del modulo è stabile anche quando è un contenitore: il `const` è profondo
(`docs/moduli in cpl2.md` sezione 2), quindi `const array[int] TAB := [10, 20]` letto da una funzione
pura dà lo stesso valore a ogni chiamata, e `TAB[0] := 1` è un errore a runtime.

### 5.2 Che cosa legge e modifica una funzione: `reads` e `modifies`

`pure` dice "niente". Per tutte le altre funzioni si può dire **quali variabili del modulo** leggono e modificano, dopo i parametri, dove vanno
`local` e `pure`:

```cpl2
var int! totale := 0, letti := 0
var dict[int] conti := {}

proc leggi() modifies letti
  letti := letti + 1
end
proc registra(str! nome, int! n) modifies conti, totale
  conti[nome] := n
  totale := totale + n
end
func int! somma() reads totale modifies nil
  result := totale
end
proc azzera() modifies totale
  totale := 0
  leggi()
end
proc prova()
  totale := 10
  leggi()
  assert totale = 10
end
```

Le liste le controlla `verify` (righe scelte):

```
$ ./cpl2-verify --all --no-overflow m
m:4: modifies of leggi proved
m:7: modifies of registra proved
m:11: reads of somma proved
m:11: modifies of somma proved
m:14: modifies of azzera refuted
  error: not in the list: letti (line 5 of leggi)
m:21: assert proved
```

`azzera` è sbagliata perché **conta anche quello che fanno le funzioni chiamate**: `letti` va aggiunta alla lista.

- Nella lista vanno le variabili del modulo, anche dichiarate dopo o prese con `from`, e i **moduli importati**: `modifies q` è qualunque cosa dello
  stato di `q` e dei moduli che `q` importa. Le costanti non contano. Un altro nome è un errore di compilazione: `'zz' is not a variable of this module nor
  an imported module`.
- In un metodo ci vanno anche gli **attributi** del suo oggetto, scritti `this.x`; `this` da solo vuol dire "qualunque attributo":

  ```cpl2
  var int! operazioni := 0
  class Conto
    var int! saldo := 0
    var dict[int]! voci := {}
    proc versa(str! nome, int! n) reads operazioni, this.saldo, this.voci modifies operazioni, this.saldo, this.voci
      saldo := saldo + n
      voci[nome] := n
      operazioni := operazioni + 1
    end
  end
  ```

  Un nome senza `this` è sempre una variabile del modulo. Contano gli attributi propri, ereditati e `local`; non le costanti. Se manca
  un attributo l'obbligo è `refuted`: `error: not in the list: this.voci (line 7)`. Fuori da un metodo il compilatore dice `'this' is allowed
  only in the lists of a method`. Un nome sbagliato, `'w' is not a variable attribute of this class`, lo dice il compilatore se la classe
  non ha basi, altrimenti `verify`. Contano anche gli attributi letti dagli stati e dagli invarianti della classe.
- `nil` è la lista vuota. Senza una clausola quel lato non è limitato: `modifies letti` da solo non dice niente sulle letture. Quello che è in `modifies` si
  può anche leggere.
- Modificare vuol dire assegnare la variabile, passarla con `@`, o cambiarne il contenuto **attraverso il suo nome**: `conti["a"] := 1`, `conti.x := 1`,
  `elenco.Append(1)`, `registro.WriteLine("x")` con un `File`.
- Una lista lunga continua sulla riga dopo con `\`.
- `reads ?` e `modifies ?` chiedono la lista a `elaborate` (`docs/elaborazione in cpl2.md` 3.3). `cpl2-verify --effects` la stampa per ogni funzione, anche
  senza clausole.
- In un generatore riguardano il corpo, e valgono anche per chi lo crea chiamandolo (`docs/generatori in cpl2.md` 8).
- `pure` non si combina con le due clausole: `a pure func cannot have 'reads' or 'modifies'`.

**A runtime non c'è nessun controllo** e nessun costo: le clausole le usa solo `verify`. L'esito può essere:

| esito | significato |
|---|---|
| `proved` | la lista contiene tutto quello che il codice può leggere o modificare |
| `refuted` | manca qualcosa: `error:` dice quale variabile, a che riga e in quale funzione |
| `not proved` | non si sa: `reason:` dice dove il codice chiama qualcosa che `verify` non segue |

Restano `not proved` le chiamate di un valore (`f()` con `f` una variabile), di un metodo su un oggetto che potrebbe essere di una classe derivata (anche
`this.m()` e `m()` dentro la classe), e l'accesso a un membro di un valore `any`, che potrebbe avere un accessore.

**Limite:** le modifiche fatte attraverso un **altro nome** dello stesso oggetto non si contano: dopo `var dict[int] d := conti`, `d["a"] := 1` cambia
anche `conti`; lo stesso vale per un parametro e per gli attributi di un altro oggetto (`p.x := 1`, con `p` un parametro). Per questo, dopo ogni chiamata, `verify` considera comunque sconosciuto il
contenuto degli oggetti: le clausole non rendono mai sbagliato un altro `proved`. Non si contano nemmeno gli invarianti che una classe derivata aggiunge.

---

## 6. Blocchi `begin`

Un blocco `begin ... end` dà a un pezzo di codice qualsiasi il suo contratto, con le stesse regole di
una funzione:

```
var int saldo := 100
begin "prelievo"
  pre saldo >= 30 : "saldo insufficiente"
  post saldo = old.saldo - 30
  saldo := saldo - 30
end
? saldo        -- 70
```

- L'**etichetta** fra virgolette è facoltativa e serve solo a dare un nome al blocco.
- Si può usare dove si può scrivere un'istruzione: modulo, corpi, cicli, blocchi annidati.
- `pre` va in testa al blocco, `post` in testa o in fondo; anche la freccia (`begin "prelievo" saldo
  >= 30 >> saldo >= 0`). I `post` si controllano alla fine del blocco e vedono i valori finali delle
  sue variabili.
- `old.x` è il valore all'ingresso **nel blocco**. In un ciclo si salva di nuovo a ogni giro.
- Il blocco è un blocco di visibilità: le sue `var` non esistono dopo l'`end`.
- Per `verify` il `pre` di un blocco è un obbligo, verificato dove si entra nel blocco.

---

## 7. Scrivere le condizioni

### 7.1 `implies`

`a implies b` vale come `(not a) or b`, in cortocircuito: con `a` falso `b` non si calcola. Si usa per
le condizioni con un caso:

```
func int dividi(int a, int b)
  pre b <> 0 implies a >= 0
  result := a
end
```

`implies` ha la precedenza più bassa fra gli operatori logici ed è associativo a destra.

### 7.2 Confronti concatenati

`a < b < c`, `a <= b <= c`, `a < b <= c` e `a <= b < c` valgono come la congiunzione dei due confronti.
I tre termini si calcolano una volta sola. I termini possono essere al massimo tre e gli operatori
solo `<` e `<=`.

```
assert 0 <= k < 10
```

### 7.3 Quantificatori: `all` ed `exists`

Per parlare di **tutti** gli elementi di una collezione o di un intervallo:

```
all T v in collezione : predicato
all T v, U k in collezione : predicato        -- valore e chiave
all T i := a to b [step s] : predicato        -- intervallo di interi (anche downto)
exists ...                                    -- le stesse forme
```

```
func int! massimo(array[int!]! a)
  pre a.Len > 0 : "array vuoto"
  post exists int! v in a : v = result        -- il risultato e' un elemento
  post all int! v in a : v <= result          -- e nessuno e' piu' grande
  ...
end

proc ordina(array[int]! a)
  post all int i := 0 to a.Len - 2 : a[i] <= a[i + 1]
  ...
end
```

- **Cortocircuito.** `all` si ferma al primo predicato falso, `exists` al primo vero.
- **Dominio vuoto.** Su un dominio vuoto `all` vale `true` ed `exists` vale `false`.
- **La variabile** è dichiarata dal quantificatore, con il tipo obbligatorio. Esiste solo nel
  predicato, non nella collezione né negli estremi.
- **Precedenza.** Il predicato si estende fin dove può a destra: `all ... : p and q` quantifica `p and
  q`. Come operando di `and`/`or` o di un confronto, il quantificatore va fra parentesi.
- **Errori nel predicato.** Valgono come ovunque, per esempio un indice fuori range. Si proteggono con
  i limiti giusti o con `implies`: `all int i := 0 to n : i < a.Len implies a[i] > 0`.
- **Costo.** Un quantificatore è un ciclo: costa un giro sulla collezione ogni volta che il contratto
  si controlla.

---

## 8. Contratti nei metodi

Nei metodi i contratti funzionano allo stesso modo: i nomi degli attributi si leggono direttamente, e
`old.saldo` salva l'attributo all'ingresso.

```
class Conto
  var int saldo := 0
  func int preleva(int importo)
    pre importo <= saldo
    post saldo = old.saldo - importo
    post result = importo
    saldo := saldo - importo
    result := importo
  end
end
```

### 8.1 I contratti ereditati

Chi ha in mano un `Conto` legge il contratto di `Conto` e ci conta, anche se l'oggetto è di una classe derivata. Per questo un
metodo ridefinito deve mantenere anche i **`post`** della base, oltre ai suoi:

```
class Conto
  var int! saldo := 0
  proc Preleva(int! importo)
    pre importo > 0 and importo < 1000
    post saldo = old.saldo - importo
    saldo := saldo - importo
  end
end
class ConCommissione(Conto)
  proc Preleva(int! importo)
    importo := importo + 1
    inherited(importo)
  end
end
class Limitato(Conto)
  proc Preleva(int! importo)
    pre importo > 0 and importo <= 10
    inherited(importo)
  end
end
proc paga(Conto! c)
  var int! prima := c.saldo
  c.Preleva(50)
  assert c.saldo = prima - 50
end
```

`paga(ConCommissione())` si ferma sulla riga del `post` di `Conto` (con `-c` o `--contracts`):

```
m:5: m.ConCommissione.Preleva does not keep the post of m.Conto.Preleva
```

Se il `post` ha un messaggio, segue dopo i due punti. Le regole:

- il `post` della base vede i parametri **passati da chi chiama**, anche se la ridefinizione li cambia: qui 50, non 51. Un
  parametro `@` è la variabile di chi chiama, con il valore finale;
- vale solo se all'ingresso valevano i `pre` della base. Una ridefinizione può accettare di più, e per quei valori la base non
  prometteva niente;
- il **`pre`** non si eredita: una ridefinizione senza `pre` accetta tutto. Un `pre` più severo di quello della base è
  sbagliato, ma lo dice solo `verify`, perché serve una dimostrazione: quando il programma gira si ferma lì, con `pre failed`;
- lo stesso per le interfacce `<I>`, e per tutte le classi sotto, anche se in mezzo c'è un'altra ridefinizione;
- una classe `not liskov` (`docs/classi in cpl2.md` 2.4) non promette i suoi `post`, tranne quelli dei metodi dichiarati `liskov`; passa quelli che ha ereditato;
- chi **implementa** (`class C <I>`) mantiene i `post` di `I`, tranne quelli che nominano un membro `local` di `I`, che `C` non
  ha. Se il `local` sta in un `pre`, in un `old.x` o nello stato di quel metodo, di quel metodo non si chiede nessun `post`. Chi
  **deriva** (`class C(I)`) ha anche i `local`, quindi li mantiene tutti;
- non si ereditano i `post` che nominano una variabile del corpo, o un parametro che il corpo assegna: parlano di valori che chi
  chiama non conosce. Nemmeno quelli di `Init`, di `Done` e dei metodi generici.

Quando la base promette troppo ci sono due rimedi: un `post` più debole (`saldo <= old.saldo - importo`) o `not liskov`.

`verify` trova i due errori senza eseguire niente, e dimostra l'`assert` di `paga` per ogni `Conto`, anche di classi non ancora
scritte:

```
$ ./cpl2-verify --no-overflow m
m:12: pre of Conto.Preleva refuted
  counterexample: importo = 999, this.saldo = 0
m:13: post of Conto.Preleva refuted
  counterexample: importo = 1, this.saldo = 0
m:17: pre wider than Conto.Preleva refuted
  counterexample: importo = 11, this.saldo = 0
verify: 15 proved (2 assuming attributes), 3 refuted, 0 not proved
```

Un metodo scritto dentro uno **stato** della classe (`with` nel corpo, `docs/classi in cpl2.md`,
sezione 9) ha un `pre` implicito: l'istanza deve essere nello stato, altrimenti `m: the instance is
not in state m.C.Nome`. Si controlla prima dei `pre` scritti.

---

## 9. `verify`: dimostrare i contratti

Qui c'è un riassunto; il manuale completo è `docs/verify in cpl2.md`.

```sh
./cpl2-comp prog.cpl
./cpl2-verify prog.pcd            # il .pcd si puo' omettere: ./cpl2-verify prog
./cpl2-verify --all prog          # elenca anche gli obblighi dimostrati
./cpl2-verify --no-overflow prog  # senza gli obblighi overflow
./cpl2-verify --solver /path/z3 prog
```

`verify` legge il p-code, non esegue niente, e per ogni **obbligo** chiede a un risolutore SMT (`z3`)
se esiste un input che lo viola.

### 9.1 Gli obblighi

I principali (l'elenco completo è in `docs/verify in cpl2.md`, sezione 3):

| obbligo | da dove viene |
|---|---|
| `assert` | ogni `assert` |
| `invariant` | ogni invariante di ciclo, all'ingresso del ciclo e alla fine di ogni giro |
| `invariant of C` | gli invarianti della classe `C`: alla fine dei suoi metodi, dopo la costruzione, dopo una scrittura da fuori |
| `post` | ogni `post`, nella sua funzione |
| `pre` | il `pre` di un blocco `begin` |
| `pre of f` | il `pre` di `f`, **in ogni punto in cui `f` è chiamata** |
| `overflow` | `+ - *`, meno unario, `/`, `div`, il passo del `for` |
| `division by zero` | `/ div mod` |
| `operand` | un operando che renderebbe l'operazione un errore: `nil` o un bool in un'aritmetica, una condizione non bool, un confronto fra tipi incompatibili |
| `type of x` | una scrittura (`var`, assegnazione, `result :=`, argomento di una chiamata risolta) in una variabile dichiarata `int`, `bool`, `str`, `float`, `date`, `datetime`, `clocktime`, una classe del modulo, `array[...]`, `dict[...]`, `tuple[...]`, con o senza `!`, un'istanziazione di una classe generica del modulo, un'astratta, un enum, un'unione, un alias o un tipo `with` del modulo |
| `name x`, `member x of C`, `name x of q` | un nome che né il modulo né la funzione né la classe dichiarano (a runtime `x name not found`), un membro che la classe non ha, un nome che il modulo `q` non dichiara |
| `argument p of f`, `arguments of f` | il tipo degli argomenti di un built-in; l'abbinamento degli argomenti ai parametri |
| `implementation of f` | la chiamata di un'astratta |
| `class C`, `import q` | la dichiarazione di una classe; un modulo importato, che ci dev'essere |
| `for i`, `for each` | l'inizio di un ciclo: estremi interi e passo del segno giusto, una collezione da visitare |
| `index`, `key` | un indice o una chiave che ci devono essere |
| `type of element`, `modifiable` | una scrittura in un contenitore: il tipo dell'elemento, il valore non congelato da un `const` |
| `state of C.m`, `state for x` | la chiamata di un metodo e la scrittura di un attributo di uno stato |
| `constraint T of f`, `type arguments of f` | gli argomenti di tipo di una generica |
| `infer n of p` | una chiamata inferita di una generica con parametri valore: i valori dedotti dagli argomenti devono coincidere |

Come ipotesi `verify` usa:
- i `pre` della funzione in cui si trova;
- gli `assume`;
- gli invarianti di ciclo, in testa al ciclo;
- i `post` delle funzioni chiamate, dopo la chiamata.

### 9.2 Gli esiti

| esito | significato |
|---|---|
| `proved` | vale sempre (per un'esecuzione con `--typecheck`) |
| `proved assuming laws`, `... attributes`, `... containers` (anche insieme) | vale se valgono le leggi del modulo; se gli attributi `T!` hanno un valore e gli oggetti rispettano i loro invarianti; se i contenitori hanno il marchio del loro slot e non sono congelati (`docs/verify in cpl2.md` 4) |
| `refuted` | il risolutore ha trovato input che lo violano: segue un `counterexample:` |
| `not proved` | né dimostrato né confutato: un'approssimazione (ciclo, chiamata opaca, tipo non modellato), con un `possible counterexample:` |
| `unsupported <PCODE>` | l'unità si è fermata su un costrutto che `verify` non conosce |

Il codice di uscita è 1 se qualcosa è `refuted`, altrimenti 0. Gli errori di `verify` stesso (file,
solutore mancante) danno 2.

### 9.3 Un esempio

```
func int! assoluto(int! x)
  post result >= 0
  if x < 0
    result := -x
  else
    result := x
  end
end

func int! media(int! a, int! b)
  pre a >= 0 and b >= 0
  post result <= a or result <= b
  result := (a + b) div 2
end

func int! dimezza(int! n)
  pre n > 0
  result := n div 2
end

var int! z := dimezza(0)
```

```
$ ./cpl2-verify v1
v1:4: overflow refuted
  counterexample: x = -9223372036854775808
v1:13: overflow refuted
  counterexample: a = 1, b = 9223372036854775807
v1:21: pre of dimezza refuted
verify: 4 proved, 3 refuted, 0 not proved
```

Tre errori veri, nessuno visibile a occhio:

- **riga 4:** `-x` con `x` uguale al minimo degli interi a 64 bit trabocca (in cpl2 è un errore,
  `integer overflow`);
- **riga 13:** `a + b` trabocca con due interi grandi, anche se la media starebbe in un `int`;
- **riga 21:** `dimezza(0)` viola `pre n > 0`.

I due `post` invece sono `proved` (si vedono con `--all`). Il controesempio si può rieseguire con
l'interprete: deve fallire con il messaggio dell'obbligo.

### 9.4 Come aiutare `verify`

- **`T!` invece di `T`.** I tipi senza `!` ammettono `nil`, e un `int` che può essere `nil` rende ogni
  aritmetica un possibile errore `operand`. Molti `refuted` spariscono dichiarando `int!`.
- **`pre` per gli input,** che diventano ipotesi nel corpo e obblighi in ogni chiamata.
- **`assume` per i fatti esterni** che `verify` non può conoscere.
- **`post` per le funzioni chiamate:** dopo la chiamata `verify` conosce del risultato solo il tipo e i
  `post`.
- **`invariant` per i cicli:** in testa a un ciclo `verify` sa delle variabili che il ciclo scrive solo
  il tipo e gli invarianti (`docs/verify in cpl2.md`, sezione 5.3).

### 9.5 Limiti attuali

`verify` modella i **valori** solo per interi e booleani. Di stringhe, float, date, contenitori e
oggetti conosce il genere o la classe (così può controllare `type of x`), non il valore. I cicli e i
quantificatori rendono il percorso **approssimato** (gli invarianti di ciclo aiutano); le chiamate non risolte (metodi su un
ricevente che può essere di una derivata, `inherited`, spread) rendono sconosciuto il risultato e le variabili che possono
cambiare. Lì ci si può aspettare `not proved`, mai un `proved` o un `refuted` sbagliato.

Le chiamate **risolte** usano `pre` e `post` del chiamato fino a profondità 3: le funzioni del modulo,
con argomenti posizionali, per nome, `@v` e variadici; quelle dei moduli importati (senza `@v`); i
metodi su un'istanza costruita nella stessa funzione; le func generiche del modulo quando i vincoli
valgono certamente e i tipi sono scritti (`f[int](x)`) o dedotti esattamente. I dettagli sono in
`docs/verify in cpl2.md`, sezione 5.4. Una func del modulo che non
lascia mai `result` a `nil` lo dice a chi la chiama (il risultato non è `nil`).

Un errore certo (`assert 1 = 2`, `nil` in un `int!`) non ferma la verifica: il codice dopo si verifica
come se l'errore fosse corretto, quindi un obbligo successivo può essere `refuted` anche se
l'esecuzione si fermerebbe prima.

---

## 10. Cosa non c'è ancora

- Invarianti: un invariante di un `repeat` è per `verify` un semplice `assert` in fondo al corpo, e un
  invariante che contiene un quantificatore non diventa un'ipotesi in testa al ciclo; gli invarianti
  delle classi generiche e di altri moduli non sono usati da `verify`.
- **Contratti ereditati:** quelli dei metodi generici; gli invarianti che una derivata aggiunge su un attributo ereditato. Le
  leggi delle funzioni astratte ci sono, come test e, se a una riga, come ipotesi di `verify`
  (`docs/leggi in cpl2.md`); `verify` non le dimostra e non usa quelle con un corpo.
- Spegnere solo una parte dei contratti (per esempio i `post`), e la rimozione dal `.pcd` dei controlli
  dimostrati da `verify` (il formato `CALL <n> V` esiste, ma `verify` non riscrive ancora niente).
- `old` che fotografa il contenuto di un contenitore, e `old(espressione)`.
- **Purezza:** la mutazione degli oggetti in una funzione pura (`a[i] :=`, `o.x :=` su un altro
  oggetto, `Append` su un parametro) e le chiamate implicite in un contratto (accessori, `Slice`,
  predicati `with`, stati) non sono controllate; `pure` non si scrive nelle firme; `reads` e
  `modifies` non parlano degli attributi (`modifies this.x`) né del contenuto dei parametri, e una ridefinizione o l'implementazione di
  un'astratta non deve rispettare le liste di quella che ridefinisce.
- **Freccia:** `->` come sinonimo di `implies`.
- I quantificatori come formule per il risolutore (servono gli array nel modello di `verify`) e sul
  dominio di un tipo (`all punto z : ...`).
- I predicati di libreria con significato noto al risolutore: `Sorted`, `Permutation`, `Count`...
- `verify`: i valori di stringhe, float e contenitori, le chiamate con spread, i metodi su un ricevente
  che può essere di una derivata, gli stati e gli invarianti delle classi generiche e di altri moduli, i
  tipi `with` dentro unioni e contenitori (elenco completo in `docs/verify in cpl2.md`, sezione 8).
