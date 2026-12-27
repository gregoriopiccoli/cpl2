# La delega in cpl2

Una classe può contenere un oggetto e usarlo per fare una parte del proprio lavoro. Con `delegate` non serve riscrivere a mano i
metodi e gli attributi che passano la richiesta a quell'oggetto: lo fa la classe. È il modo di scrivere un decoratore, un proxy, un
adattatore, o un oggetto composto da più parti.

Ogni blocco ```` ```cpl2 ```` è un programma intero, seguito dal suo output con `./interpreter -c`. Le classi in generale sono in
`docs/classi in cpl2.md`. Nei messaggi `m` è il nome del modulo.

## 1. Il primo esempio

Una finestra, e una finestra con la barra di scorrimento che ne contiene un'altra:

```cpl2
class Finestra
  var str! titolo := "senza titolo"
  var int! width := 100
  proc allarga(int! n)
    width := width + n
  end
  proc disegna()
    ? titolo, " larga ", width
  end
end

class ConScrollbar <Finestra>
  var Finestra! f delegate
  proc Init(Finestra! w)
    f := w
  end
  proc disegna()
    f.disegna()
    ? "  con la barra"
  end
end

var Finestra w := Finestra()
var ConScrollbar s := ConScrollbar(w)
s.titolo := "Posta"
s.allarga(20)
s.disegna()
? w.titolo, " ", w.width
? (s is Finestra)
```

```output
Posta larga 120
  con la barra
Posta 120
true
```

Le due parti si leggono così:

- `<Finestra>` dice **che cosa** la classe deve avere: i membri di `Finestra`;
- `var Finestra! f delegate` dice **chi** fa quelli che la classe non scrive: l'oggetto in `f`.

`ConScrollbar` scrive solo `disegna`. `titolo`, `width` e `allarga` arrivano da `f`: `s.width` è `s.f.width`, `s.allarga(20)` è
`s.f.allarga(20)`. Per tutto il programma `s` è una `Finestra`: si può passare dove ne serve una.

`delegate` va dopo la lista del `var` e dopo il valore iniziale, insieme a `local` se c'è: `var Lista! l := Lista() local delegate`.
Non è una parola riservata.

## 2. Perché non derivare

`class ConScrollbar(Finestra)` riceve anche lei i membri di `Finestra`, ma **è** quella finestra. Con la delega ne **contiene** una:

| | `class B(A)` | `class B <A>` con un delegato |
|---|---|---|
| gli attributi di `A` | sono di `B` | restano nell'oggetto delegato |
| si sceglie quando | si scrive la classe | si costruisce l'oggetto, e si può cambiare dopo |
| combinazioni | una classe per ognuna | si avvolge un oggetto nell'altro |
| `this` nei metodi di `A` | l'oggetto `B` | il delegato (sezione 4) |

La terza riga è la ragione dei decoratori: bordo e barra si combinano senza scrivere una classe `ConBordoEScrollbar`.

```cpl2
class Finestra
  var int! width := 100
  proc disegna()
    ? "finestra ", width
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
  proc disegna()
    ? "bordo"
    f.disegna()
  end
end

var Finestra! tutto := ConBordo(ConScrollbar(Finestra()))
tutto.width := 30
tutto.disegna()
```

```output
bordo
finestra 30
barra
```

`tutto.width := 30` attraversa il bordo e la barra e arriva alla finestra più interna.

## 3. Attributi: niente copie

Un attributo inoltrato non ha una casella nella classe che delega. Si legge e si scrive quello del delegato **in quel momento**, quindi se
il delegato cambia, cambia anche il valore:

```cpl2
class Conto
  var int! saldo := 0
end
class Vista <Conto>
  var Conto! c delegate
  proc Init(Conto! x)
    c := x
  end
end
var Conto a := Conto()
a.saldo := 10
var Conto b := Conto()
b.saldo := 500
var Vista v := Vista(a)
? v.saldo
v.c := b
? v.saldo
v.saldo := 7
? a.saldo, " ", b.saldo
```

```output
10
500
10 7
```

### 3.1 `get_x` e `set_x`

La classe può mettere un accessore al posto di un attributo inoltrato. Se ne scrive uno solo, l'altra metà va al delegato:

```cpl2
class Finestra
  var int! width := 100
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
var ConBordo b := ConBordo(Finestra())
? b.width
b.width := 50
? b.width, " ", b.f.width
```

```output
110
60 50
```

Il tipo deve restare quello dell'attributo.

Un `get_x` può fare qualunque lavoro. Chi legge `w.width` però pensa di leggere un attributo: se la lettura cambia qualcosa che si vede da
fuori, `verify` lo segnala (sezione 8).

## 4. `this` in un metodo inoltrato

È il punto a cui stare più attenti. **In un metodo inoltrato `this` è il delegato**, perché `s.ridisegna()` vale `s.f.ridisegna()`:

```cpl2
class Finestra
  proc disegna()
    ? "finestra"
  end
  proc ridisegna()
    disegna()
  end
end
class ConScrollbar <Finestra>
  var Finestra! f := Finestra() delegate
  proc disegna()
    f.disegna()
    ? "barra"
  end
end
class Completa(ConScrollbar)
  proc ridisegna()
    disegna()
  end
end
ConScrollbar().ridisegna()
? "--"
Completa().ridisegna()
```

```output
finestra
--
finestra
barra
```

`ridisegna` è di `Finestra`, che non sa niente della barra: chiama il suo `disegna`. Se la barra serve anche lì, il decoratore scrive il suo
`ridisegna`, come `Completa`.

È voluto. Se `this` restasse il decoratore, il risultato dipenderebbe da quali metodi `Finestra` chiama al suo interno: un cambiamento
interno di `Finestra` romperebbe i decoratori.

Nei metodi scritti nella classe che delega, `this` è la sua istanza, e **i nomi nudi non passano dal delegato**: si scrive `f.width` o
`this.width`, non `width`. La differenza fra i due: `this.width` usa il `get_width` della classe, se c'è, `f.width` no.

## 5. Più delegati

Ogni delegato dà i membri che ha:

```cpl2
class Lettore
  func str! leggi()
    result := "letto"
  end
end
class Scrittore
  proc scrivi(str! t)
    ? "scrivo ", t
  end
end
class Canale <Lettore, Scrittore>
  var Lettore! da := Lettore() delegate
  var Scrittore! verso := Scrittore() delegate
end
var Canale k := Canale()
k.scrivi(k.leggi())
```

```output
scrivo letto
```

Se lo stesso membro è nelle classi di due delegati, la classe deve scriverlo e scegliere. Altrimenti la dichiarazione fallisce: l'ordine dei
delegati non decide mai.

## 6. Che cosa si inoltra

Si inoltra un membro quando `<I>` lo chiede e la classe non lo ha, né suo né ereditato da una base. Si decide quando si dichiara la classe,
sui tipi scritti, non sull'oggetto che si troverà nel delegato.

| membro di `I` | |
|---|---|
| metodi, anche generici, e attributi | sì |
| `Eq`, `Slice`, `Storeslice`, `Multislice`, `Multistoreslice`, `Call` | sì: `v[0]`, `v = x`, `v(1)` vanno al delegato |
| enum | sì: `s.tono.scuro` |
| stati con nome | sì: valgono quando valgono per il delegato, `s.Visibile` e `s is Finestra.Visibile` |
| `Init`, `Done`, `Clone`, `Print` | no: sono della classe |
| membri `local` | no: `<I>` non li chiede |

Un membro che il delegato ha ma `I` no si raggiunge passando dal delegato, `s.f.nome`.

Una classe derivata da una che delega inoltra gli stessi membri. Può ridefinire un metodo inoltrato, e con `inherited()` lo raggiunge; non un
attributo.

## 7. Contratti e invarianti

Una chiamata inoltrata controlla (con `-c`) i contratti del metodo sul delegato, e poi i `post` di `I` anche sul decoratore. Una chiamata o una
scrittura fatta da fuori controlla anche gli invarianti del decoratore:

```cpl2
class Finestra
  var int! width := 100
  proc allarga(int! n)
    pre n >= 0
    post width = old.width + n
    width := width + n
  end
end
class Bloccata <Finestra>
  var Finestra! f := Finestra() delegate
  func int! get_width()
    result := 5
  end
end
class Larga <Finestra>
  var Finestra! f := Finestra() delegate
  invariant f.width >= 10 : "troppo stretta"
end
try
  Bloccata().allarga(3)
catch (error e)
  ? e.Message()
end
try
  Larga().width := 3
catch (error e)
  ? e.Message()
end
```

```output
m.Bloccata.allarga does not keep the post of m.Finestra.allarga
width: invariant: troppo stretta
```

`Bloccata` dice di essere una `Finestra`, ma dopo `allarga(3)` la sua larghezza non è cresciuta di 3.

## 8. `verify`

- `class C` controlla i delegati con le regole e i messaggi dell'interprete (sezione 9).
- Un parametro `Finestra! p` può essere un decoratore di un altro oggetto. Dopo la scrittura di un altro oggetto, `verify` non dà più per
  noto il valore di `p.width`.
- `get_x changes nothing visible`: su un `get_x` al posto di un attributo inoltrato. È `not proved`, con il motivo, se modifica una variabile
  del modulo o un attributo non `local`. Un risultato salvato in un attributo `local` va bene.
- `set_x changes no module variable`: lo stesso per `set_x`, solo per le variabili del modulo.

Gli ultimi due non sono mai `refuted`: il programma non si ferma, ma chi usa l'oggetto come una `Finestra` non se lo aspetta. Il resto è in
`docs/verify in cpl2.md` 5.5.

## 9. Errori

Quando si dichiara la classe:

| messaggio | causa |
|---|---|
| `the delegate f needs an interface: class C <...>` | manca `<I>` |
| `the type of the delegate f is any, not a class` | il tipo di un delegato dev'essere una classe, con o senza `!` |
| `x of m.I is in the classes of two delegates, a and b` | la classe deve scrivere `x` |
| `class m.C does not implement m.I.p` | né la classe né un delegato hanno `p` |
| `get_x is str!, not int! as attribute x of m.I ...` | il tipo dell'accessore |
| `'x' is forwarded by base class m.C and cannot be redefined` | una derivata dichiara un attributo inoltrato |

Durante l'esecuzione, usando un membro inoltrato:

```cpl2
class Finestra
  var int! width := 100
end
class Cornice <Finestra>
  var Finestra f delegate
end
var Cornice c := Cornice()
try
  ? c.width
catch (error e)
  ? e.Message()
end
c.f := c
try
  ? c.width
catch (error e)
  ? e.Message()
end
```

```output
width: the delegate f of m.Cornice is nil
width: the delegates of m.Cornice form a cycle
```

Dal compilatore: `'delegate' is allowed only in a class body` e `'delegate' cannot be inside a with`.

## 10. Cosa non c'è ancora

- Un modo per far restare `this` il decoratore in un metodo inoltrato: è escluso apposta (sezione 4).
- Un modulo che delega a un altro: solo le classi.
- In `verify`: le interfacce e i delegati di altri moduli (`class C not proved`), il corpo e i contratti dei metodi inoltrati (la chiamata è
  sconosciuta), gli invarianti del decoratore dopo una chiamata o una scrittura inoltrata.
