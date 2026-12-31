# I generatori in cpl2

Un **generatore** è una func che consegna molti valori, uno alla volta, a chi li chiede. Fra un valore e l'altro si ferma e tiene
le sue variabili; può anche non finire mai, perché decide chi lo usa quando smettere.

Ogni blocco `cpl2` di questo manuale è un programma intero, e il blocco `output` che lo segue è quello che stampa con
`./cpl2 -c`.

## Indice

1. L'esempio di partenza
2. Usarlo a mano: `Next`, `Eof`, `Close`
3. Quando gira il corpo
4. Parametri, precondizioni, tipi
5. Generatori in catena e ricorsivi
6. Metodi
7. Errori
8. `verify`
9. Regole in breve
10. Cosa non c'è ancora

---

## 1. L'esempio di partenza

`generator` va dopo i parametri, con gli altri modificatori. Il tipo scritto nella firma è quello **di un elemento**. `yield`
consegna un valore e ferma la func in quel punto.

```cpl2
func int pari() generator
  var int i := 0
  while true
    yield i
    i := i + 2
  end
end

for each int v in pari() while v < 10
  ??v, " "
end
? "fine"
? [v * v for each int v in pari() until v = 6]
```
```output
0 2 4 6 8 fine
[0,4,16,36]
```

`pari` non finisce mai: la chiusura la scrive chi consuma, con `while` (prima del corpo) o `until` (dopo il corpo) nella testa del
`for each`. Un generatore può anche finire da solo, quando il corpo arriva in fondo.

## 2. Usarlo a mano: `Next`, `Eof`, `Close`

La chiamata **crea** il generatore e lo dà come valore, di tipo `generator[int]`. Ogni chiamata ne crea uno nuovo, indipendente
dagli altri.

| | che cosa fa | se è finito |
|---|---|---|
| `g.Next()` | dà l'elemento seguente | errore `Next: the generator is finished` |
| `g.Eof()` | `true` se non ci sono altri elementi | `true` |
| `g.Close()` | lo ferma: il resto del corpo non si esegue | niente |

```cpl2
func int conta(int! n) generator
  for int i := 1 to n
    yield i
  end
end

var generator[int]! g := conta(3)
while not g.Eof()
  ? g.Next()
end

var generator[int]! a := conta(1000000), b := conta(5)
? a.Next(), " ", a.Next(), " ", b.Next()
a.Close()
? a.Eof(), " ", b.Eof()
```
```output
1
2
3
1 2 1
true false
```

- `Close` è comoda con un generatore infinito tenuto in una variabile. Non è obbligatoria: un generatore che nessuno usa più si libera
  da solo.
- Per sapere se c'è un altro elemento `Eof` deve calcolarlo, quindi esegue il corpo fino al prossimo `yield`. L'elemento trovato non si
  perde: lo dà il `Next` seguente.

Un generatore si scorre **una volta sola**. Dopo un `for each` interrotto si riprende da dove era arrivato, tranne l'elemento che ha
fermato il ciclo: `while` ha dovuto prenderlo per esaminarlo. Alla fine del ciclo un generatore in una variabile non viene chiuso.

Un `generator[T]` vale anche come `Iterable[T]`, insieme ai file e alle classi che si scorrono (`docs/classi in cpl2.md` 6.3): un parametro `Iterable[int]! r` li accetta tutti.

```cpl2
func int conta(int! n) generator
  for int i := 1 to n
    yield i
  end
end

var generator[int]! g := conta(6)
for each int v in g while v < 3
  ? v
end
? "poi ", g.Next()
? [v for each int v in g]
? [v for each int v in g]
```
```output
1
2
poi 4
[5,6]
[]
```

## 3. Quando gira il corpo

La chiamata controlla gli argomenti e i `pre`, poi si ferma: il corpo parte alla prima richiesta di un elemento. Corpo e chi consuma si
alternano, non girano mai insieme.

```cpl2
func str passi() generator
  ? "  corpo: inizio"
  yield "uno"
  ? "  corpo: fra i due"
  yield "due"
  ? "  corpo: fine"
end

var generator[str]! g := passi()
? "creato"
for each str s in g
  ? "ricevuto ", s
end
```
```output
creato
  corpo: inizio
ricevuto uno
  corpo: fra i due
ricevuto due
  corpo: fine
```

Se il corpo legge una variabile del modulo, vede il valore che ha in quel momento: chi consuma può averla cambiata.

## 4. Parametri, precondizioni, tipi

I parametri sono quelli di ogni func (default, variadici, per nome), tranne quelli per riferimento. Un argomento sbagliato o un `pre` falso è un
errore **della chiamata**, non del primo `Next` (la riga di un `pre` falso è, come sempre, quella del `pre`).

```cpl2
func int da(int! inizio, int! passo := 1) generator
  pre passo > 0 : "il passo dev'essere positivo"
  var int! i := inizio
  while true
    yield i
    i := i + passo
  end
end

? [v for each int v in da(10, passo := 5) until v >= 25]
try
  var any g := da(1, 0)
catch (error e)
  ? e.Line(), ": ", e
end
```
```output
[10,15,20,25]
2: pre: il passo dev'essere positivo
```

`generator[T]` è un tipo come gli altri: per variabili, parametri, risultati, `is`, `switch type`, argomenti dei generici. Un
`generator[int]` va bene dove serve un `generator[int|str]` o un `generator[any]`, perché da un generatore si può solo leggere. L'inferenza dei
generici deduce `T` dal tipo dell'elemento.

```cpl2
func [T] T primi(generator[T] g, int! n) generator
  var int! k := 0
  while k < n and not g.Eof()
    yield g.Next()
    k := k + 1
  end
end
func str lettere() generator
  yield "a"
  yield "b"
  yield "c"
end

var any p := primi(lettere(), 2)
? p, " ", (p is generator[str]), " ", (p is generator[int])
? [s for each str s in p]
```
```output
<generator m.primi[str]> true false
[a,b]
```

Con `-c` ogni `yield` controlla il valore sul tipo dell'elemento: `yield: value x is not compatible with type int`.

## 5. Generatori in catena e ricorsivi

Un generatore può consumarne un altro: ogni valore attraversa tutta la catena prima che si calcoli il seguente, senza array
intermedi.

```cpl2
func int numeri() generator
  var int! i := 1
  while true
    yield i
    i := i + 1
  end
end
func int quadrati(generator[int]! da) generator
  for each int v in da
    yield v * v
  end
end
func int dispari(generator[int]! da) generator
  for each int v in da with v mod 2 = 1
    yield v
  end
end

? [v for each int v in dispari(quadrati(numeri())) while v < 100]

class nodo
  var int! v := 0
  var any sin, des
  proc Init(int! x, any s, any d)
    v := x
    sin := s
    des := d
  end
  func int visita() generator
    for each any figlio in [sin] with figlio <> nil
      for each int x in figlio.visita()
        yield x
      end
    end
    yield v
    for each any figlio in [des] with figlio <> nil
      for each int x in figlio.visita()
        yield x
      end
    end
  end
end
? [x for each int x in nodo(5, nodo(2, nodo(1), nodo(3)), nodo(8)).visita()]
```
```output
[1,9,25,49,81]
[1,2,3,5,8]
```

Una catena molto lunga, costruita in un ciclo (`g := passa(g)` migliaia di volte), ha gli stessi limiti di una ricorsione altrettanto
profonda.

## 6. Metodi

Un metodo può essere un generatore, anche in una classe generica o dentro uno stato, e si ridefinisce e si chiama con `inherited` come gli altri. Gli
invarianti della classe si controllano a ogni `yield` e alla fine del corpo, quando chi consuma è fuori dall'istanza.

```cpl2
class conto
  var int! saldo := 0
  invariant saldo >= 0
  func int versa(int! rata, int! volte) generator
    for int i := 1 to volte
      saldo := saldo + rata
      yield saldo
    end
  end
end

var conto c := conto()
for each int s in c.versa(10, 4) until s >= 30
  ? s
end
? "saldo ", c.saldo
```
```output
10
20
30
saldo 30
```

## 7. Errori

Un errore nel corpo arriva a chi ha chiesto l'elemento, con la riga del corpo. Dopo, il generatore è finito.

```cpl2
func int inversi() generator
  for int i := 2 downto 0
    yield 10 div i
  end
end

var generator[int]! g := inversi()
try
  for each int v in g
    ? v
  end
catch (error e)
  ? "riga ", e.Line(), ": ", e
end
? g.Eof()
```
```output
5
10
riga 3: integer division by zero
true
```

A runtime:

| messaggio | quando |
|---|---|
| `Next: the generator is finished` | `Next` senza altri elementi, o dopo `Close` |
| `Next: the generator is running` | il corpo di un generatore usa il generatore stesso (anche `Eof`, `Close`, `for each`) |
| `yield: value x is not compatible with type int` | con `-c`, un `yield` del tipo sbagliato |
| `k: generators have no key` | `for each v, k in g` |

Del compilatore:

| messaggio | quando |
|---|---|
| `'yield' is allowed only in a generator` | manca `generator` nella firma |
| `'yield' cannot be inside a try` | anche in `catch` e `finally`; un `try` senza `yield` dentro va bene |
| `'generator' is allowed only for a func` | su una proc |
| `a generator cannot have reference parameters` | `T@ x`: la variabile di chi chiama potrebbe non esserci più |
| `'result' cannot be used in a generator` | i valori li dà `yield` |
| `'post' cannot be used in a generator` | anche con la freccia `>> B` |
| `a generator cannot be 'native'` | con il C++ scritto a mano; `native auto` va bene |

## 8. `verify`

- La chiamata dà gli obblighi `pre of f`; ogni `yield` dà `type of yield`.
- `g.Next()` dà **`pre of generator.Next`**: c'è un altro elemento. È dimostrato dopo `not g.Eof()`, se nel frattempo non è girato altro codice;
  è confutato dopo `g.Close()`.
- Un generatore il cui corpo non può arrivare alla fine **non finisce**: `Next` è dimostrato anche senza `Eof`. Vale per il risultato della
  chiamata, o per una variabile dichiarata con quella chiamata e usata solo con `Next`, `Eof`, `for each` e `Close`; non più dopo un `Close`,
  né dopo un `catch`.
- Dopo un `yield`, e all'inizio del corpo, le variabili del modulo e il contenuto degli oggetti sono sconosciuti: intanto è girato altro codice.
  Parametri e variabili locali restano noti.
- Un `for each` su un generatore, o su un valore `any` che potrebbe esserlo, ha a ogni giro gli effetti di una chiamata.

Per promettere qualcosa sui valori si usa un tipo `with`. Ogni `yield` lo deve rispettare, e chi consuma lo ritrova dichiarando la variabile con
lo stesso tipo:

```cpl2 verify
type int! with this mod 2 = 0 tpari
func tpari pari() generator
  var int! i := 0
  while i < 1000000
    yield i * 2
    i := i + 1
  end
end
proc usa()
  for each tpari v in pari()
    assert v mod 2 = 0
  end
end
proc chiuso()
  var generator[tpari]! g := pari()
  g.Close()
  g.Next()
end
```
```verify
m:5: overflow not proved
m:17: pre of generator.Next refuted
verify: 3 proved, 1 refuted, 1 not proved
```

`reads` e `modifies` di un generatore riguardano il suo corpo. Chi lo **crea** con una chiamata che `verify` conosce li eredita; chi scorre un generatore
ricevuto da altri ha effetti sconosciuti.

Con `pure` è puro il corpo; `Next`, `Eof` e `Close` non lo sono mai, perché cambiano il generatore. In un `assert` quindi si scrive prima `var bool! e :=
g.Eof()`.

## 9. Regole in breve

- `generator` e `yield` sono parole riservate.
- `yield` si scrive solo nel corpo del generatore, a qualunque profondità di `if` e cicli, mai in un `try`.
- Il corpo può essere vuoto o non arrivare a nessun `yield`: il generatore è finito da subito.
- Un generatore si stampa `<generator m.pari>`. `const` non lo congela, `Clone()` di un contenitore non lo copia (la copia usa lo stesso), `Save` lo
  rifiuta.
- `start g(x)` esegue il corpo in un thread e dà un canale invece di un generatore: si legge allo stesso modo (`docs/thread in cpl2.md` 10).
- Con `native auto` un generatore si traduce in C++ come le altre func (`docs/librerie native in cpl2.md`, 16).
- Nei `for each` paralleli (`{k:v for each int k:int v in a : b}`) i due generatori devono finire insieme.

## 10. Cosa non c'è ancora

- `post` in un generatore, per dire che cosa vale quando finisce.
- `yield` dentro un `try`.
- `Next` con un valore di riserva per quando è finito.
- `yield` di tutti gli elementi di un altro generatore in una volta: si scrive il `for each`.
- `pure generator[T]` come tipo, che direbbe che il corpo non modifica niente di condiviso.
- Catene in cui ogni anello gira da solo in un thread senza scrivere `start` (`parllelism.cpl`).
