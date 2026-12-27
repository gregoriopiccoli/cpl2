# Gli stati delle classi in cpl2

Questo è un manuale introduttivo sugli **stati** di una classe: che cosa sono, come si dichiarano, che
effetto hanno sui metodi e sugli attributi, come diventano tipi e predicati, e come si descrivono i
cambi di stato nelle funzioni. I dettagli delle classi sono in `docs/classi in cpl2.md` (sezione 9 per
un riassunto degli stati), quelli dei contratti in `docs/contratti in cpl2.md`.

Ogni esempio è stato compilato ed eseguito con `./cpl2 -c` (o senza `-c`, quando è detto): gli
output e i messaggi riportati sono quelli reali. Il modulo di ogni esempio si chiama `m`, quindi i
messaggi nominano `m.Porta`, `m.Conto`...; i numeri prima dei due punti nei messaggi presi con
`try`/`catch` sono le righe dell'esempio.

---

## 1. Che cos'è uno stato

Molti oggetti hanno un **ciclo di vita**: una porta è chiusa o aperta, un file è aperto o chiuso, una
pila è vuota o no. Alcune operazioni hanno senso solo in certi momenti: si apre una porta chiusa, si
legge da un file aperto, si toglie da una pila che non è vuota.

In cpl2 questo si dice direttamente nella classe: uno **stato** è una condizione sugli attributi
dell'istanza, con un nome, e i metodi e gli attributi scritti dentro lo stato **valgono solo quando la
condizione è vera**. Così:

- i metodi di uno stato sono **parziali**: si possono chiamare solo quando l'istanza è nello stato;
- gli attributi di uno stato si **scrivono** solo nello stato;
- il nome dello stato è, nella **classe**, un identificatore che vale come **tipo** (le istanze che
  sono in quello stato) e, nell'**istanza**, un **predicato** (`true` o `false`);
- una funzione può dire, con la freccia dei contratti, **da quale stato parte e in quale arriva**.

---

## 2. Dichiarare uno stato: `with`

Nel corpo di una classe un blocco

```
with <condizione> [Nome]
  <metodi e attributi>
end
```

dichiara uno stato. La condizione si scrive come il corpo di un metodo: vede gli attributi, `this`, i
nomi del modulo. Il nome è facoltativo. Gli stati si possono **annidare**: uno stato interno vale solo
quando vale anche quello esterno.

```
class Porta
  var bool aperta := false
  var bool aChiave := false

  with not aperta Chiusa
    proc chiudiAChiave()
      aChiave := true
    end
    with not aChiave Libera
      proc apri()
        aperta := true
      end
    end
  end

  with aperta Aperta
    var str ospite
    proc chiudi()
      aperta := false
    end
  end
end

var Porta p := Porta()
? p.Chiusa, " ", p.Libera, " ", p.Aperta
p.apri()
? p.Chiusa, " ", p.Libera, " ", p.Aperta
p.ospite := "Anna"
p.chiudi()
? p.ospite
try
  p.ospite := "Bruno"
catch (error e)
  ? e.Line(), ": ", e.Message()
end
p.chiudiAChiave()
try
  p.apri()
catch (error e)
  ? e.Line(), ": ", e.Message()
end
```

Output (con `-c`):

```
true true false
false false true
Anna
32: ospite: the instance is not in state m.Porta.Aperta
10: apri: the instance is not in state m.Porta.Libera
```

- `p.Chiusa`, `p.Libera`, `p.Aperta` sono i **predicati** dello stato (sezione 5): all'inizio la porta
  è chiusa e libera; dopo `apri()` è aperta.
- `Libera` è dentro `Chiusa`: è vero solo se la porta è chiusa **e** non è chiusa a chiave. Una porta
  aperta non è `Libera`, anche se `aChiave` è `false`.
- L'ultimo errore nomina lo stato **più esterno fra quelli falsi**: la porta è chiusa ma a chiave, quindi
  manca `Libera`. Se la porta fosse aperta, il messaggio nominerebbe `Chiusa`.

### 2.1 Stati senza nome

Uno stato senza nome funziona allo stesso modo, ma non ha predicato né tipo, e i messaggi indicano la
riga del `with`:

```
class Contatore
  var int n := 0
  with n < 3
    proc incrementa()
      n := n + 1
    end
  end
end
var Contatore c := Contatore()
c.incrementa()
c.incrementa()
c.incrementa()
c.incrementa()
```

Output (con `-c`):

```
m:4: incrementa: the instance is not in the with state of line 3 of m.Contatore
```

### 2.2 La condizione

- Si valuta **ogni volta** che serve (all'ingresso di un metodo dello stato, a ogni scrittura di un suo
  attributo, a ogni lettura del predicato): non è memorizzata.
- Può chiamare solo funzioni e metodi **pure** (`docs/classi in cpl2.md`, 8.4): una chiamata a una
  funzione non pura è un errore quando la condizione si valuta.
- Deve dare un `bool`. Con `-c` il controllo di tipo lo dice come `result: value 1 is not compatible
  with type bool`; senza `-c` è `with: the condition is not a bool: 1`.

```
var int conta := 0
func bool impuro(int x)
  result := x > 0
end
class A
  var int v := 1
  with impuro(v) Ok
    proc p()
    end
  end
end
var A a := A()
a.p()
```

Output (con `-c`):

```
m:7: impuro is not pure
```

### 2.3 Che cosa non può stare in uno stato

- `Init`: `Init cannot be inside a with` (errore di compilazione). Il costruttore deve sempre poter
  girare.
- Un attributo con un valore iniziale: `an attribute inside a with cannot have an initializer`
  (errore di compilazione). Il valore iniziale si scrive prima che l'istanza sia in uno stato.
- Gli invarianti di classe (`an invariant cannot be inside a with`) e gli attributi costanti (`a
  constant attribute cannot be inside a with`).

---

## 3. Metodi parziali

Un metodo scritto dentro uno stato ha un **`pre` implicito**: all'ingresso l'istanza deve essere nello
stato, altrimenti `<metodo>: the instance is not in state m.<Classe>.<Stato>`. Il controllo si fa prima
dei `pre` scritti, e l'errore è sulla riga della dichiarazione del metodo.

```
func bool positivo(int x) pure
  result := x > 0
end

class Conto
  var int saldo := 0
  with positivo(saldo) Attivo
    proc preleva(int n)
      saldo := saldo - n
      ? "dentro: ", Attivo
    end
  end
  proc versa(int n)
    saldo := saldo + n
  end
  proc svuota()
    preleva(saldo)
  end
end

var Conto k := Conto()
k.versa(5)
k.preleva(5)
? k.Attivo
var any f := k.preleva
try
  f(1)
catch (error e)
  ? e.Line(), ": ", e.Message()
end
try
  k.svuota()
catch (error e)
  ? e.Line(), ": ", e.Message()
end
try
  k.Attivo := true
catch (error e)
  ? e.Line(), ": ", e.Message()
end
? Conto.Attivo
```

Output (con `-c`):

```
dentro: false
false
8: preleva: the instance is not in state m.Conto.Attivo
8: preleva: the instance is not in state m.Conto.Attivo
37: Attivo: a constant cannot be assigned
m.Conto.Attivo
```

- Il controllo vale **comunque il metodo sia chiamato**: con il punto (`k.preleva(5)`), come valore
  (`f := k.preleva`), con il nome nudo da un altro metodo (`preleva(saldo)` in `svuota`), con
  `inherited`.
- Si controlla **solo all'ingresso**: dentro il corpo l'istanza può uscire dallo stato. È così che un
  metodo fa una **transizione**: `preleva(5)` porta il saldo a 0 e stampa `dentro: false`, senza errore.
- `k.Attivo` non si può assegnare (sezione 5).

### 3.1 Ridefinire un metodo in una derivata

Una ridefinizione può solo **allargare** lo stato in cui il metodo si può chiamare, mai restringerlo:
chi usa una `Conto` deve poter usare allo stesso modo una sua derivata.

- Una derivata può ridefinire **fuori da ogni stato** un metodo che nella base è in uno stato: il metodo
  ridefinito si chiama sempre.

```
class Conto
  var int saldo := 0
  with saldo > 0 Attivo
    proc preleva(int n)
      saldo := saldo - n
    end
  end
  proc versa(int n)
    saldo := saldo + n
  end
end

-- ridefinire fuori dallo stato allarga il metodo: va sempre bene
class ContoFido(Conto)
  proc preleva(int n)
    saldo := saldo - n
  end
end

var ContoFido f := ContoFido()
f.preleva(10)
? f.saldo, " ", f.Attivo, " ", (f is Conto.Attivo), " ", (f is ContoFido.Attivo)
```

Output (con `-c`):

```
-10 false false false
```

- Una derivata **non** può ridefinire dentro uno stato un metodo che nella base è fuori dagli stati
  (o, in generale, mettere in uno stato la ridefinizione di un metodo ereditato): l'errore arriva alla
  dichiarazione della classe.

```
class Conto
  var int saldo := 0
  proc preleva(int n)
    saldo := saldo - n
  end
end
class ContoProtetto(Conto)
  with saldo > 0 Attivo
    proc preleva(int n)
      saldo := saldo - n
    end
  end
end
```

Output (con `-c`):

```
m:13: class m.ContoProtetto: preleva redefines a method inside a with: a redefinition can only widen the state
```

Gli stati si ereditano: `ContoFido.Attivo` è lo stato `Attivo` visto da `ContoFido`.

---

## 4. Attributi parziali

Un attributo dichiarato dentro uno stato è **protetto**:

- si **legge** sempre (anche fuori dallo stato: `p.ospite` dopo `chiudi()` dà ancora `Anna`
  nell'esempio della sezione 2);
- si **scrive** solo quando l'istanza è nello stato, da fuori o da un metodo: altrimenti `<attributo>:
  the instance is not in state ...` (`ospite: the instance is not in state m.Porta.Aperta`);
- non può avere un valore iniziale (sezione 2.3): parte da `nil`. Se è un `T!`, la costruzione non pretende che abbia un valore
  (per gli altri attributi `T!` sì), ma con `-c` leggerlo prima di averlo scritto è `ospite: used before being assigned`.

**L'ordine delle scritture conta.** In una transizione si scrive prima l'attributo che fa entrare
nello stato e poi quelli protetti; uscendo, prima quelli protetti e poi quello che fa uscire. Per
esempio, aprendo un file si scrive prima lo stato (`status := Opened`) e poi la modalità (`mode := R`),
chiudendolo prima `mode := nil` e poi `status := Closed`.

---

## 5. Nella classe un identificatore, nell'istanza un predicato

Il nome di uno stato è un **membro costante** della classe, ereditato dalle derivate. Che cosa vale
dipende da dove lo si legge:

- **nella classe** (`Conto.Attivo`) è un **tipo**: le istanze di `Conto` (o di una derivata) che in
  quel momento sono nello stato. Si stampa come `m.Conto.Attivo`;
- **nell'istanza** (`k.Attivo`, o `Attivo` nudo in un metodo) è un **predicato**: `true` se l'istanza
  è nello stato adesso, `false` altrimenti. Si calcola a ogni lettura, valutando la catena delle
  condizioni dalla più esterna;
- non si può assegnare né nella classe né nell'istanza: `Attivo: a constant cannot be assigned`.

```
? k.Attivo           -- false (il predicato)
? Conto.Attivo       -- m.Conto.Attivo (il tipo)
```

---

## 6. Sottotipi con uno stato

Poiché `Classe.Stato` è un tipo, si usa dovunque si usa un tipo:

- **`is`**: `(p is Pila.NonVuota)` è vero se `p` è una `Pila` e adesso non è vuota;
- **parametri e variabili**, con `-c`: `proc mostra(Pila.NonVuota p)` rifiuta una pila vuota;
- **`switch type`**: sceglie il ramo in base allo stato del momento;
- **vincoli dei generici**: `func [T<Pila.NonVuota>] ...` accetta come argomento di tipo solo
  `Pila.NonVuota` o uno stato contenuto in lui.

Uno stato annidato è un **sottotipo** di quello che lo contiene, e ogni stato è un sottotipo della
classe: `Pila.Piena` ≤ `Pila.NonVuota` ≤ `Pila`.

```
class Pila
  var array[int] dati := []
  with dati.Len > 0 NonVuota
    func int cima()
      result := dati[dati.Len - 1]
    end
    with dati.Len >= 3 Piena
    end
  end
  proc metti(int v)
    dati.Append(v)
  end
end

-- un parametro che accetta solo pile non vuote (con -c)
proc mostra(Pila.NonVuota p)
  ? "cima: ", p.cima()
end

var Pila p := Pila()
? (p is Pila), " ", (p is Pila.NonVuota)
try
  mostra(p)
catch (error e)
  ? e.Line(), ": ", e.Message()
end
p.metti(7)
mostra(p)

-- switch type sceglie lo stato del momento
proc descrivi(Pila q)
  switch type q
    case Pila.Piena
      ? "piena"
    case Pila.NonVuota
      ? "con qualcosa"
    else
      ? "vuota"
  end
end
descrivi(Pila())
descrivi(p)
p.metti(8)
p.metti(9)
descrivi(p)

-- uno stato annidato e' un sottotipo di quello che lo contiene
var Pila.Piena pp := p
var Pila.NonVuota nv := pp
? (p is Pila.Piena), " ", nv.cima()

-- un generico vincolato a uno stato
func [T<Pila.NonVuota>] int prima(T x)
  result := x.cima()
end
? prima[Pila.Piena](p)
```

Output (con `-c`):

```
true false
23: p: value <instance of m.Pila> is not compatible with type m.Pila.NonVuota
cima: 7
vuota
con qualcosa
piena
true 9
9
```

- Il primo `mostra(p)` fallisce **alla chiamata**, con il messaggio del controllo di tipo sul parametro:
  la pila è vuota.
- In `switch type` i `case` si provano in ordine: lo stato più stretto (`Pila.Piena`) va prima.
- `var Pila.NonVuota nv := pp` va bene perché `Pila.Piena` è contenuto in `Pila.NonVuota`.

### 6.1 Il tipo vale "adesso"

Il controllo si fa nel momento della scrittura o della chiamata: se poi l'istanza cambia stato, la
variabile non lo sa. Un argomento di tipo che non è contenuto nel vincolo è rifiutato all'istanziazione:

```
class Pila
  var array[int] dati := []
  with dati.Len > 0 NonVuota
    func int togli()
      result := dati.Remove(dati.Len - 1)
    end
  end
  proc metti(int v)
    dati.Append(v)
  end
end
func [T<Pila.NonVuota>] int prima(T x)
  result := 0
end
var Pila p := Pila()
p.metti(1)
var Pila.NonVuota nv := p
? nv.togli(), " ", nv.NonVuota, " ", (nv is Pila.NonVuota)
try
  ? prima[Pila](p)
catch (error e)
  ? e.Line(), ": ", e.Message()
end
```

Output (con `-c`):

```
1 false false
20: func m.prima: m.Pila does not satisfy the constraint m.Pila.NonVuota of T
```

Qui `nv` è dichiarata `Pila.NonVuota`, ma dopo `togli()` la pila è vuota: `nv.NonVuota` e `(nv is
Pila.NonVuota)` dicono `false`. Il tipo garantisce lo stato al momento dell'assegnazione, non dopo.

Con `--contracts` da solo i parametri non si controllano, ma un metodo dello stato chiamato sull'istanza sbagliata
fallisce comunque con il suo `pre` implicito (senza opzioni non si controlla niente): con l'esempio della sezione 6 il primo
`mostra(p)` dà `4: cima: the instance is not in state m.Pila.NonVuota`.

### 6.2 Classi generiche

Anche gli stati di una classe generica sono tipi, uno per istanziazione. Si raggiungono con un alias
(`Scatola[int].Piena` scritto direttamente in un'espressione non si accetta):

```
class [T] Scatola
  var array[T] cose := []
  with cose.Len > 0 Piena
  end
  proc metti(T v)
    cose.Append(v)
  end
end
type Scatola[int] SI
var SI s := SI()
s.metti(4)
? (s is SI.Piena)
class Strano
  var int v := 1
  with v Ok
    proc p()
    end
  end
end
Strano().p()
```

Output (con `-c`):

```
true
m:15: result: value 1 is not compatible with type bool
```

La prima riga è lo stato `Piena` di `Scatola[int]` attraverso l'alias `SI`; la seconda è la condizione
`v`, che non è un `bool` (sezione 2.2).

---

## 7. Cambi di stato nelle funzioni

Un metodo dentro uno stato dice da dove **parte**. Per dire dove **arriva** si usano i contratti:
`post`, o meglio la **freccia** sulla riga della firma (`docs/contratti in cpl2.md`, sezione 3.3):

```
proc chiudi() Aperto >> Chiuso       -- pre Aperto, post Chiuso
proc chiudi() >> Chiuso              -- solo il post
func bool apri(int p) >> iif(result, Aperto, Chiuso)
```

`A >> B` è un `pre A` più un `post B`, e i messaggi sono il testo della condizione (`pre: r.Chiuso`,
`post: Chiuso`). Dentro un metodo il nome nudo dello stato è il predicato dell'istanza; in una funzione
del modulo si scrive sul parametro (`r.Chiuso`). Così una funzione qualunque, non solo un metodo, può
promettere una transizione dei suoi argomenti.

```
class Rubinetto
  var bool aperto := false
  var int litri := 0
  with not aperto Chiuso
    func bool apri(int pressione) >> iif(result, Aperto, Chiuso)
      aperto := pressione > 0
      result := aperto
    end
  end
  with aperto Aperto
    proc chiudi() >> Chiuso
      aperto := false
    end
    proc versa(int n) >> Aperto
      litri := litri + n
    end
    proc guasto() Aperto >> Chiuso
      litri := 0
    end
  end
end

-- una funzione del modulo che promette una transizione del suo argomento
proc riempi(Rubinetto r, int n) r.Chiuso >> r.Chiuso and r.litri >= n
  if r.apri(1)
    r.versa(n)
    r.chiudi()
  end
end

var Rubinetto r := Rubinetto()
? r.apri(0), " ", r.Chiuso
riempi(r, 10)
? r.litri, " ", r.Chiuso
r.apri(2)
try
  r.guasto()
catch (error e)
  ? e.Line(), ": ", e.Message()
end
try
  riempi(r, 5)
catch (error e)
  ? e.Line(), ": ", e.Message()
end
```

Output (con `-c`):

```
false true
10 true
17: post: Chiuso
24: pre: r.Chiuso
```

- `apri` parte da `Chiuso` (lo stato in cui è scritto) e arriva in `Aperto` o in `Chiuso` secondo il
  risultato: `iif(result, Aperto, Chiuso)`.
- `versa` resta in `Aperto` (`>> Aperto`), `chiudi` torna in `Chiuso`.
- `guasto` ripete lo stato di partenza nella freccia (`Aperto >>`): dentro uno stato è solo un `pre` in
  più, dopo quello implicito. Il suo corpo non chiude il rubinetto, quindi il `post: Chiuso` fallisce.
- `riempi` è una proc del modulo: promette che un rubinetto chiuso resta chiuso e contiene almeno `n`
  litri. La seconda chiamata fallisce sul `pre` perché il rubinetto è rimasto aperto.

### 7.1 `state`: affermare lo stato di un oggetto

`state <oggetto>.<Stato>` è un'istruzione: dice che in quel punto l'oggetto dev'essere in quello stato. Se non lo è, il
programma si ferma con un messaggio che nomina l'oggetto. Più stati si separano con la virgola.

`switch state <oggetto>` sceglie il ramo in base allo stato: nei `case` si scrivono solo i nomi, uno o più, e `case nil`
per un oggetto che manca. Vince il primo `case` vero. Senza un `else`, se nessun ramo va bene non si fa niente.

```
class Canale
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
proc mostra(Canale c)
  switch state c
    case Opened
      ? "aperto: ", c.leggi()
      c.chiudi()
    case Closed
      ? "chiuso"
    case nil
      ? "nessun canale"
  end
end
var Canale a := Canale(), b := Canale()
a.apri()
state a.Opened, b.Closed
mostra(a)
mostra(a)
mostra(nil)
try
  state a.Opened
catch (error e)
  ? e.Line(), ": ", e.Message()
end
```

Output (con `-c` o `--contracts`):

```
aperto: riga
chiuso
nessun canale
35: state: a is not in state m.Canale.Opened
```

- L'oggetto è un nome con i suoi punti e indici: `state f.Opened`, `state this.Opened`, `state reti.canali[i].Opened`. In un
  metodo lo stato dell'istanza si scrive `state this.Opened`.
- In fondo si può scrivere un **messaggio**, come in `assert`: `state a.Opened, b.Closed : "canali non pronti"`. È uno solo per tutta
  l'istruzione, e prende il posto di quello normale quando un oggetto non è nello stato o è `nil`: `state: canali non pronti`. È
  un'espressione qualunque, che può chiamare solo funzioni `pure`. Un nome di stato sbagliato mantiene il suo errore.
- `state` è un contratto, come `assert`: si controlla con `-c` o `--contracts`. Rispetto ad `assert f.Opened` ha un messaggio più chiaro
  (`state: f is nil`, `state: class m.Canale has no state Opend`) e accetta solo stati, non attributi.
- `state` **non è una parola riservata**: una variabile può chiamarsi `state`. È il comando solo all'inizio di
  un'istruzione, seguito sulla stessa riga da un nome o da `this`; `state := 1`, `state.x := 1` e `state(1)` usano la variabile.
- In uno `switch state` un nome di stato sbagliato è un errore quando il suo `case` viene provato.
- Funzionano anche con i file, `state f.Opened`, e con i socket, `state s.Connected` (`docs/moduli in cpl2.md` 4.2, `docs/socket in cpl2.md` 2).

### 7.2 Un risultato con uno stato

Un tipo con uno stato si può usare per il risultato di una func. Con `-c` il tipo di `result` si controlla quando lo si
assegna e **di nuovo alla fine della func**: chi la chiama riceve un oggetto che è davvero in quello stato.

```
class Canale
  var bool! aperto := false
  with aperto Opened
    func str! leggi()
      result := "riga"
    end
  end
  proc apri() >> Opened
    aperto := true
  end
  proc chiudi() >> not Opened
    aperto := false
  end
end
func Canale.Opened! nuovo()
  var Canale! c := Canale()
  c.apri()
  result := c
end
func Canale.Opened! sbagliata()
  var Canale! c := Canale()
  c.apri()
  result := c
  c.chiudi()                         -- result e' lo stesso oggetto
end
? nuovo().leggi()
try
  sbagliata()
catch (error e)
  ? e.Line(), ": ", e.Message()
end
```

Output (con `-c`):

```
riga
25: result: value <instance of ris.Canale> is not compatible with type ris.Canale.Opened!
```

Il controllo alla fine vale per tutti i tipi che possono smettere di valere: stati, tipi `with`, contenitori. L'errore è sulla
riga dell'`end`.

---

## 8. `verify` e gli stati

`verify` (`docs/verify in cpl2.md`) conosce gli stati delle classi del modulo:

- dentro un metodo parziale lo stato **vale all'ingresso**: è un'ipotesi, come un `pre`;
- chiamare un metodo parziale dà l'obbligo **`state of C.m`**: l'istanza dev'essere nello stato;
- scrivere un attributo parziale dà l'obbligo **`state for x`**;
- `o.Nome` vale la condizione dello stato (e quella degli stati che lo contengono); `C.Nome` è un
  tipo: un parametro dichiarato `C.Nome` è nello stato all'ingresso, una scrittura in una variabile
  `C.Nome` dà `type of x`.

La condizione si calcola eseguendo la funzione nascosta del `with` sull'istanza. Se l'istanza è
**certamente** della classe (costruita lì con `C(args)`, `Init` compreso), l'obbligo si può dimostrare o confutare; se può
essere di una derivata (un parametro, un attributo, `this`) resta `not proved` quando non si dimostra,
mai `refuted`.

```
class Conto
  var int! saldo := 0
  with saldo > 0 Attivo
    proc preleva()
      saldo := saldo - 1
    end
  end
  proc apri(int! n) n > 0 >> Attivo
    saldo := n
  end
end

proc uno()
  var Conto c := Conto()
  c.preleva()
end
proc due()
  var Conto c := Conto()
  c.apri(10)
  c.preleva()
end
proc tre(Conto! c)
  c.preleva()
  if c.Attivo
    c.preleva()
  end
end
proc quattro(Conto.Attivo! c)
  c.preleva()
end
```

```
$ ./cpl2-verify --all conti
conti:3: operand proved assuming attributes
conti:5: operand proved
conti:5: overflow proved
conti:5: type of saldo proved
conti:8: post proved
conti:11: class Conto proved
conti:15: state of Conto.preleva refuted
conti:19: pre of Conto.apri proved
conti:20: state of Conto.preleva proved
conti:23: state of Conto.preleva not proved
  possible counterexample: c = <other value>, c.saldo = 0
conti:25: state of Conto.preleva proved
conti:29: state of Conto.preleva proved
verify: 10 proved (1 assuming attributes), 1 refuted, 1 not proved
```

- In `uno` il conto è appena costruito con `saldo` a 0: `preleva` fallisce davvero (`preleva: the
  instance is not in state conti.Conto.Attivo`).
- In `due` la freccia di `apri` dice che dopo la chiamata il conto è `Attivo`.
- In `tre` la prima chiamata non si dimostra (`c` può avere saldo 0); la seconda sì, perché sta
  dentro `if c.Attivo`.
- In `quattro` il tipo del parametro garantisce lo stato.
- Riga 5: dentro `preleva` lo stato vale, quindi `saldo - 1` non va in overflow.

Anche `state` e `switch state` aiutano `verify`:

- `state c.Opened` è un obbligo con lo stesso testo; dopo quella riga lo stato è un fatto, e serve a dimostrare le chiamate
  seguenti;
- in un `case Closed` l'oggetto è `Closed`, nei rami dopo non lo è;
- uno `switch state` senza `else` dà l'obbligo **`switch state covers every state`**: dice se qualche stato è rimasto fuori. Non è
  mai `refuted`, perché a runtime non è un errore: è un avviso. Con un `else`, anche vuoto, non c'è;
- il risultato di una func dichiarato `Canale.Opened!` è in quello stato anche per chi la chiama.

```
class Canale
  var bool! aperto := false
  with aperto Opened
    proc usa()
    end
  end
  with not aperto Closed
    proc apri() >> Opened
      aperto := true
    end
  end
end
func Canale.Opened! nuovo()
  var Canale! c := Canale()
  c.apri()
  result := c
end
proc uno(Canale! c)
  state c.Opened
  c.usa()
end
proc due()
  var Canale! c := nuovo()
  c.usa()
end
proc tre(Canale! c)
  switch state c
    case Closed
      c.apri()
  end
end
```

```
$ ./cpl2-verify --all canali
canali:3: type of result proved
canali:7: operand proved assuming attributes
canali:8: post proved
canali:12: class Canale proved
canali:16: type of result proved
canali:17: type of result proved
canali:19: state c.Opened refuted
  counterexample: c = <other value>, c.aperto = false
canali:20: state of Canale.usa proved
canali:24: state of Canale.usa proved
canali:27: switch state covers every state not proved
  possible counterexample: c = <other value>, c.aperto = true
canali:29: state of Canale.apri proved
verify: 9 proved (1 assuming attributes), 1 refuted, 1 not proved
```

Una condizione che chiama un metodo di un altro oggetto (`with aiuto.pronto() Pronto`) è opaca: gli
obblighi che ne dipendono restano `not proved`.

---

## 9. Cosa non c'è ancora

- In `verify`: gli stati delle classi generiche e di altri moduli; `refuted` su un ricevente che può
  essere di una derivata; le condizioni con chiamate opache.
- **Transizioni dichiarate**: oggi una transizione si dice con un `post` o con la freccia; manca un
  modo di dichiarare nella classe quali transizioni sono possibili.
- **Restringere un tipo** dopo un test (`if f.Aperto` non fa di `f` un `File.Aperto`).
- Gli attributi protetti dentro una transizione: la freccia non sospende il controllo delle scritture,
  quindi l'ordine delle scritture conta (sezione 4).
- Sottostati dichiarati da una derivata dentro uno stato della base; una guardia
  contro la ricorsione (una condizione che chiama un metodo del proprio stato gira per sempre).
- Gli stati scritti direttamente nei tipi delle classi generiche (`Scatola[int].Piena`).
