# Usare oggetti di un altro programma: `ipc`

Con il modulo nativo `ipc` un programma offre i suoi oggetti e un altro programma ne chiama i metodi, come se fossero suoi. I due programmi
girano sulla stessa macchina e sono dello stesso utente. Il nome viene da *inter-process communication*, comunicazione fra processi.

Serve per esempio a tenere in un programma solo i dati che usano in molti, a dividere un calcolo fra più programmi, a comandare un programma da un altro. Per parlare con
un'altra macchina, o con programmi non scritti in cpl2, ci sono i socket (`docs/socket in cpl2.md`).

Ogni blocco `cpl2` è un programma intero e il blocco `output` che lo segue è quello che stampa con `./cpl2 -c`. Quando l'esempio è
fatto di più programmi, ogni blocco ha il nome del suo file: si avviano in finestre diverse, prima quello che offre gli oggetti.

## Indice

1. L'esempio di partenza
2. Offrire un oggetto: `Register`
3. Servire le chiamate: `Serve`
4. Chiamare: `Object` e il `Proxy`
5. Argomenti e risultati sono copie
6. Errori
7. Non aspettare per sempre: `timeout`
8. Quando si eseguono le chiamate
9. Più chiamate insieme: `multithread` e `threads`
10. I gruppi: `Servers`
11. Chi può chiamare
12. `verify`
13. Quanto costa, e quando usarlo
14. Dal vecchio cpl
15. Tutte le operazioni e gli errori
16. Cosa non c'è ancora

---

## 1. L'esempio di partenza

`banca.cpl` offre un conto:

```cpl2 file=banca.cpl
import ipc

class Conto
  var int! saldo := 0
  func int! Versa(int! n)
    saldo := saldo + n
    result := saldo
  end
  func int! Saldo()
    result := saldo
  end
  proc Chiudi()
    server.Unregister()
  end
end

var ipc.Server server := ipc.Register("conto", Conto())
if server = nil
  raise("la banca è già aperta")
end
? "chiamate servite: ", ipc.Serve()
```

`cliente.cpl` lo usa:

```cpl2 file=cliente.cpl
import ipc

var ipc.Proxy c := ipc.Object("conto")
if c = nil
  ? "la banca è chiusa"
else
  ? c.Versa(50)
  ? c.Versa(20)
  ? c.Saldo()
  c.Chiudi()
end
```

Il cliente stampa:

```output file=cliente.cpl
50
70
70
```

e la banca, che finisce quando il suo oggetto non è più offerto:

```output file=banca.cpl
chiamate servite: 4
```

- `ipc.Register(nome, oggetto)` offre l'oggetto con un nome.
- `ipc.Serve()` aspetta le chiamate e le esegue.
- `ipc.Object(nome)` dà un **`Proxy`**: un rappresentante dell'oggetto vero, che resta nell'altro programma. I metodi si eseguono là.

## 2. Offrire un oggetto: `Register`

`ipc.Register(name, obj, group := "")` dà un `ipc.Server`, o `nil` se il nome è già usato da un altro server attivo. Altri due parametri, `multithread` e
`threads`, fanno eseguire le chiamate nei thread: capitolo 9.

```cpl2
import ipc

class Contatore
  var int! n := 0
  proc Piu()
    n := n + 1
  end
end

var Contatore! k := Contatore()
var ipc.Server s := ipc.Register("contatore", k)
? s, " ", s.Name
? ipc.Register("contatore", Contatore())   -- il nome è occupato

ipc.Object("contatore").Piu()              -- anche un programma può chiamare i propri oggetti
? k.n                                      -- è proprio k, non una copia

s.Unregister()
? s, " ", ipc.Object("contatore")
```
```output
<ipc.Server contatore> contatore
nil
1
<ipc.Server contatore closed> nil
```

- L'oggetto deve essere l'istanza di una classe: `Register: 5 is not an instance of a class`.
- Un programma può offrire quanti oggetti vuole, e lo stesso oggetto con più nomi.
- L'oggetto resta offerto fino a `s.Unregister()` o alla fine del programma, anche se il `Server` non si conserva in una variabile.
- Comunque finisca il programma, anche per un errore o ucciso, i suoi server spariscono e i nomi tornano liberi.
- Il nome può essere lungo al massimo 60 byte e non può essere vuoto. Maiuscole e minuscole sono diverse.

**Controllare sempre il `nil`.** Un secondo avvio dello stesso programma trova il nome occupato: è anche un modo per accorgersi che il programma gira già.

## 3. Servire le chiamate: `Serve`

Una sola `ipc.Serve()` risponde per **tutti** gli oggetti registrati, una chiamata alla volta, nell'ordine in cui arrivano (più d'una insieme per gli oggetti del capitolo 9). Il risultato è il numero di
chiamate servite.

| | quando finisce |
|---|---|
| `ipc.Serve()` | quando non resta nessun server |
| `ipc.Serve(2000)` | anche dopo 2000 millisecondi |
| `ipc.Serve(0)` | subito, dopo aver servito le chiamate già arrivate |

`ipc.Serve()` serve ai programmi che non hanno altro da fare e che senza finirebbero. Un programma che lavora può invece dare ogni tanto un'occhiata con
`ipc.Serve(0)`. `lavoro.cpl` fa un calcolo lungo, e intanto un altro programma può chiedere a che punto è, o fermarlo:

```cpl2 file=lavoro.cpl
import ipc

class Stato
  var int! fatto := 0
  var bool! fermo := false
  func int! Percento()
    result := fatto
  end
  proc Ferma()
    fermo := true
  end
end

var Stato! stato := Stato()
ipc.Register("lavoro", stato)
var int! passo := 0
while passo < 100 and not stato.fermo
  passo := passo + 1
  for int i := 1 to 200000                 -- un pezzo di lavoro
  end
  stato.fatto := passo
  ipc.Serve(0)
end
? iif(stato.fermo, "fermato", "finito")
```

`guarda.cpl`:

```cpl2 file=guarda.cpl
import ipc

var ipc.Proxy l := ipc.Object("lavoro")
if l <> nil
  var int! p := l.Percento()
  ? p > 0 and p < 100
  l.Ferma()
end
```

Con `lavoro` in esecuzione `guarda` stampa:

```output file=guarda.cpl
true
```

e `lavoro`:

```output file=lavoro.cpl
fermato
```

## 4. Chiamare: `Object` e il `Proxy`

`ipc.Object(name, server := nil, timeout := 0)` dà un `ipc.Proxy`, o `nil` se nessuno offre quel nome. Su un `Proxy` si chiamano i metodi
dell'oggetto vero nel modo solito: anche quelli ereditati, con argomenti per posizione, per nome, con `!`, e con i valori di default.

```cpl2
import ipc

class Base
  func str! Chi()
    result := "base"
  end
end

class Prezzi(Base)
  func float! Totale(float! prezzo, int! quanti := 1)
    result := prezzo * quanti
  end
  func float! get_iva()
    result := 0.22
  end
  proc interno() local
  end
end

ipc.Register("prezzi", Prezzi())
var ipc.Proxy p := ipc.Object("prezzi")
? p.Totale(2.5), " ", p.Totale(2.5, 4), " ", p.Totale(quanti := 2, prezzo := 1.5), " ", p.Totale([3.0, 2]!)
? p.Chi(), " ", p.get_iva()
var any totale := p.Totale                 -- un metodo è un valore, come su un'istanza
? p, " ", totale(10.0)
for each str! nome in ["interno", "Init", "manca"]
  try
    switch nome
      case "interno"
        p.interno()
      case "Init"
        p.Init()
      case "manca"
        p.manca()
    end
  catch (error e)
    ? e.Message()
  end
end
```
```output
2.5 10.0 3.0 6.0
base 0.22
<ipc.Proxy prezzi> 10.0
ipc: prezzi: method 'interno' not found
ipc: prezzi: method 'Init' not found
ipc: prezzi: method 'manca' not found
```

- Non si chiamano da fuori `Init`, `Done` e i metodi `local`.
- Gli **attributi non si vedono**: `p.iva` è un metodo da chiamare, non un valore. Serve un metodo che lo dia; un accessore si chiama con il suo vero
  nome, `p.get_iva()`. Assegnare è un errore: `Proxy: attributes cannot be assigned`.
- Il `Proxy` non sa che metodi ha l'oggetto: un nome sbagliato si scopre alla chiamata.
- Un `Proxy` tiene aperta una connessione. Conviene crearlo una volta e usarlo per tutte le chiamate. Si chiude da solo quando nessuno lo può più raggiungere.

## 5. Argomenti e risultati sono copie

I due programmi non hanno memoria in comune. Argomenti e risultati si scrivono nel formato di `Save` (`docs/moduli in cpl2.md` 4.2), si
spediscono e si ricostruiscono dall'altra parte.

```cpl2
import ipc

class Punto
  var int! x := 0
end

class Prova
  proc Aggiungi(array[int]! a)
    a.Append(99)
  end
  func bool! Stesso(any a, any b)
    a.Append(0)
    result := a.Len = b.Len                -- se sono lo stesso array, è cresciuto anche b
  end
  func Punto! Sposta(Punto! p)
    p.x := p.x + 1
    result := p
  end
end

ipc.Register("prova", Prova())
var ipc.Proxy c := ipc.Object("prova")
var array[int]! a := [1, 2]
c.Aggiungi(a)
? a                                        -- il metodo ha modificato la sua copia
? c.Stesso(a, a), " ", c.Stesso(a, [1, 2])
var Punto! p := Punto()
? c.Sposta(p).x, " ", p.x
```
```output
[1,2]
true false
1 0
```

Per riavere un valore modificato il metodo lo deve restituire, come `Sposta`.

**Che cosa passa.** Numeri, stringhe, bool, date, enum, `nil`, array, dizionari, tuple e istanze, anche una dentro l'altra. Un oggetto passato due volte nella
stessa chiamata resta uno solo.

**Che cosa non passa.** Funzioni, classi, file, socket, un `Proxy` o un `Server`, istanze di classi generiche: `Versa: cannot serialize ... at argument 1`. E le
referenze: `Versa: a remote method cannot take a reference`.

**Le istanze.** La classe deve essere conosciuta da tutti e due i programmi, con lo stesso nome di modulo. In pratica si mette in un modulo che importano tutti e due.
Se chi riceve non l'ha importato l'errore è `Sposta: module geo is not loaded`: un messaggio non fa mai caricare un modulo.

## 6. Errori

Un errore nel metodo **arriva a chi ha chiamato**, sulla riga della chiamata, con lo stesso messaggio e lo stesso valore di `raise`. Chi serve continua.

```cpl2
import ipc

class Fondi
  var int! mancano := 0
  proc Init(int! n)
    mancano := n
  end
end

class Conto
  var int! saldo := 10
  proc Preleva(int! n)
    pre n > 0 : "importo non valido"
    if n > saldo
      raise(Fondi(n - saldo), "fondi insufficienti")
    end
    saldo := saldo - n
  end
end

var ipc.Server s := ipc.Register("conto", Conto())
var ipc.Proxy c := ipc.Object("conto")
try
  c.Preleva(50)
catch (Fondi f)
  ? "mancano ", f.mancano
end
try
  c.Preleva(-1)
catch (error e)
  ? e.Line(), ": ", e.Message()
end
s.Unregister()
try
  c.Preleva(1)
catch (error e)
  ? e.Line(), ": ", e.Message()
end
```
```output
mancano 40
29: pre: importo non valido
35: ipc: conto: the server is closed
```

Ci sono quindi due specie di errore:

- quelli **del metodo**, con il loro messaggio. Il valore di `raise` è `nil` se non si può copiare;
- quelli **della comunicazione**, che cominciano sempre con `ipc: `: il server ha chiuso, il metodo non c'è, il tempo è scaduto.

Se il server finisce mentre si aspetta la risposta, l'errore è `ipc: conto: the server is closed`: non si sa se il metodo era stato eseguito. Un `Proxy` il cui server ha
chiuso non si ricollega: bisogna chiamare di nuovo `ipc.Object`.

## 7. Non aspettare per sempre: `timeout`

Una chiamata aspetta la risposta finché serve, anche se chi offre l'oggetto sta facendo altro e non chiama `ipc.Serve`. Con `timeout`, in millisecondi, ogni chiamata su quel
`Proxy` ha un limite.

`pigro.cpl` offre un metodo lento:

```cpl2 file=pigro.cpl
import ipc
import time

class Pigro
  func str! Dormi(int! ms)
    var int! t := time.Milliseconds()
    while time.Milliseconds() - t < ms
    end
    result := "sveglio dopo " + Str(ms)
  end
end

ipc.Register("pigro", Pigro())
? "chiamate servite: ", ipc.Serve(3000)
```

`fretta.cpl`:

```cpl2 file=fretta.cpl
import ipc

var ipc.Proxy c := ipc.Object("pigro", timeout := 200)
? c.Dormi(1)
try
  ? c.Dormi(600)
catch (error e)
  ? e.Line(), ": ", e.Message()
end
? ipc.Object("pigro").Dormi(2)             -- un Proxy senza limite: aspetta che l'altro si liberi
```

`fretta` stampa:

```output file=fretta.cpl
sveglio dopo 1
6: ipc: pigro.Dormi: timed out
sveglio dopo 2
```

e `pigro`, che ha eseguito anche la chiamata scaduta:

```output file=pigro.cpl
chiamate servite: 3
```

Due cose da sapere:

- **il metodo può essere stato eseguito lo stesso**, o esserlo più tardi: è la risposta che non è arrivata in tempo. Ripetere un `Versa` scaduto potrebbe versare due volte;
- il `Proxy` si può ancora usare. Una risposta arrivata in ritardo si butta, e non si scambia con quella di un'altra chiamata.

## 8. Quando si eseguono le chiamate

Un programma esegue le chiamate degli altri solo in due momenti:

1. durante `ipc.Serve`;
2. mentre aspetta la risposta di una **sua** chiamata su un `Proxy`.

Mai fra due istruzioni qualunque. Un oggetto non cambia quindi a metà di un calcolo, e non servono blocchi né precauzioni.

Il secondo caso permette a due programmi di chiamarsi a vicenda senza fermarsi. Ha però una conseguenza: un metodo che chiama un altro server può essere
**richiamato prima di aver finito**. Qui il magazzino, mentre aspetta il controllo, riceve un'altra richiesta:

```cpl2
import ipc

class Magazzino
  var int! pezzi := 5
  func bool! PrendiMale(int! n)
    result := false
    if pezzi >= n                          -- guarda...
      ipc.Object("controllo").Approva(n)   -- ...aspetta, e intanto pezzi può cambiare...
      pezzi := pezzi - n                   -- ...e toglie
      result := true
    end
  end
  func bool! Prendi(int! n)
    result := false
    if pezzi >= n
      pezzi := pezzi - n                   -- prima si mette in ordine l'oggetto
      ipc.Object("controllo").Approva(n)   -- poi si chiama
      result := true
    end
  end
end

class Controllo
  var bool! primo := true
  proc Approva(int! n)
    if primo
      primo := false
      if male
        ipc.Object("magazzino").PrendiMale(4)
      else
        ipc.Object("magazzino").Prendi(4)
      end
    end
  end
end

var bool! male := true
var Magazzino! m := Magazzino()
var Controllo! k := Controllo()
ipc.Register("magazzino", m)
ipc.Register("controllo", k)
var ipc.Proxy c := ipc.Object("magazzino")
c.PrendiMale(4)
? "male: ", m.pezzi

male := false
m.pezzi := 5
k.primo := true
c.Prendi(4)
? "bene: ", m.pezzi
```
```output
male: -3
bene: 1
```

La regola: **prima di chiamare un altro server, lasciare l'oggetto in ordine**, e dopo la chiamata non fidarsi di quello che si era letto prima.

- Le chiamate una dentro l'altra sono al massimo 100: oltre, `ipc: too many nested calls`.
- `ipc.Serve` dentro un metodo che si sta servendo è un errore: `Serve: already serving`.
- Alla fine del programma i server si tolgono prima che girino i `Done` degli oggetti.

## 9. Più chiamate insieme: `multithread` e `threads`

Di solito le chiamate si eseguono una alla volta, e una lenta ferma tutti gli altri clienti. `Register` può chiedere che ognuna vada in un thread:

| | le chiamate a quell'oggetto |
|---|---|
| `ipc.Register(nome, o)` | una alla volta, nel thread principale |
| `ipc.Register(nome, o, multithread := true)` | ognuna in un thread, senza un massimo |
| `ipc.Register(nome, o, threads := 8)` | in un thread, al massimo 8 insieme; le altre aspettano, in ordine di arrivo |

`threads` basta da solo. Insieme a `multithread := false` è un errore.

```cpl2
import ipc, time

var int! versati := 0 shared

class Cassa
  func int! Versa(int! n)
    time.Sleep(50)                         -- un lavoro lungo: gli altri intanto vanno avanti
    own versati
      versati := versati + n
      result := versati
    end
  end
  proc Chiudi()
    server.Unregister()
  end
end

const Cassa! cassa := Cassa()
const any server := ipc.Register("cassa", cassa, threads := 8)

var ipc.Proxy! c := ipc.Object("cassa")
? c.Versa(50)
? c.Versa(20)
c.Chiudi()
ipc.Serve()
? server

try
  ipc.Register("altra", Cassa(), threads := 8)
catch (error e)
  ? e
end
```
```output
50
70
<ipc.Server cassa closed>
Register: with multithread the object must be const
```

**L'oggetto deve essere `const`**, perché lo usano più thread insieme. I suoi attributi quindi non cambiano: quello che cambia sta in variabili `shared`, che si toccano dentro
`own`, in un canale o in un database. Un metodo segue le regole di ogni thread (`docs/thread in cpl2.md`): se usa una variabile normale del modulo, chi ha chiamato riceve
l'errore `'n' is not shared: a thread cannot use it`.

- **Quando partono.** Negli stessi momenti di prima (capitolo 8): durante `ipc.Serve` e mentre si aspetta la risposta di una propria chiamata. Quelle partite proseguono da sole.
- **Quanti posti.** `threads` vale per quel server: due oggetti non si tolgono i posti. Chi aspetta, per un `own` o per altro, tiene il suo. Un metodo che aspetta qualcosa che deve fare
  una chiamata ancora in coda resta fermo per sempre.
- **Quanti thread.** Con `multithread := true` sono tanti quante le chiamate insieme. Se i clienti possono essere molti è meglio `threads`.
- **`Serve`.** Finito il suo tempo non fa partire altre chiamate, ma aspetta quelle già partite: `ipc.Serve(100)` può durare più di 100 millisecondi. `ipc.Serve(0)` esegue tutte quelle già
  arrivate.
- **`Unregister`** si può chiamare anche dal metodo: il server si toglie appena il thread principale è in un punto di attesa. Le chiamate partite finiscono, quelle in coda
  ricevono `the server is closed`. Le altre funzioni di `ipc` e i `Proxy` restano del thread principale: un metodo eseguito in un thread non può chiamare altri server.
- **La fine del programma** aspetta le chiamate partite. Un errore del programma principale invece le ferma, e i clienti trovano il server chiuso.
- **`timeout`.** Se il cliente smette di aspettare, la chiamata prosegue lo stesso e tiene il suo posto.

## 10. I gruppi: `Servers`

`ipc.Servers()` dà i nomi di tutti i server attivi, in ordine alfabetico. Il terzo parametro di `Register`, `group`, è un'etichetta per ritrovarne insieme alcuni:

```cpl2
import ipc

class Vuota
end

ipc.Register("stampa", Vuota())
ipc.Register("calcolo2", Vuota(), group := "calcoli")
ipc.Register("calcolo1", Vuota(), group := "calcoli")
? ipc.Servers()
? ipc.Servers(group := "calcoli")
? ipc.Servers(group := "")                 -- quelli senza gruppo
? ipc.Register("stampa", Vuota(), group := "calcoli")
```
```output
[calcolo1,calcolo2,stampa]
[calcolo1,calcolo2]
[stampa]
nil
```

Il gruppo **non fa parte del nome**: il nome resta unico fra tutti i gruppi, come mostra l'ultima riga.

Un uso tipico è avviare più volte lo stesso programma e dividere il lavoro fra le copie che ci sono. `calcolatore.cpl` prende il primo nome libero:

```cpl2 file=calcolatore.cpl
import ipc

class Calcolo
  func int! Primi(int! da, int! a)         -- quanti numeri primi ci sono fra da e a
    result := 0
    for int n := da to a
      if all int d := 2 to n - 1 : n mod d <> 0
        result := result + 1
      end
    end
  end
end

var int! k := 1
var ipc.Server s := nil
while s = nil
  s := ipc.Register("calcolo" + Str(k), Calcolo(), group := "calcoli")
  k := k + 1
end
? s.Name
ipc.Serve(3000)
```

`divide.cpl` dà un pezzo a ognuno:

```cpl2 file=divide.cpl
import ipc

var array[str] nomi := ipc.Servers(group := "calcoli")
? nomi
var int! totale := 0
var int! da := 2
for each str! nome in nomi
  totale := totale + ipc.Object(nome).Primi(da, da + 999)
  da := da + 1000
end
? "primi fino a ", da - 1, ": ", totale
```

Con due calcolatori avviati, `divide` stampa:

```output file=divide.cpl
[calcolo1,calcolo2]
primi fino a 2001: 303
```

Per ora questo **divide il lavoro ma non lo accelera**: `divide` aspetta la risposta di un calcolatore prima di chiamare il successivo (sezione 15).

Fra `Servers` e `Object` un server può sparire: in un programma vero `ipc.Object(nome)` va confrontato con `nil`.

## 11. Chi può chiamare

Solo i programmi **dello stesso utente, sulla stessa macchina**. Il parametro `server` di `Object` e `Servers` accetta soltanto `nil`, `"localhost"` e `"127.0.0.1"`; con un altro
valore l'errore è `Object: only this machine is supported`.

Come funziona: ogni programma che offre oggetti ascolta su una porta di questa macchina e scrive, in una cartella che solo l'utente può leggere, un file per server con la
porta e una chiave casuale. `Object` legge la chiave e si presenta con quella; chi non ce l'ha viene chiuso fuori.

La cartella è `cpl2-ipc` dentro quella indicata da `XDG_RUNTIME_DIR`, altrimenti `/tmp/cpl2-ipc-<numero dell'utente>`. La variabile d'ambiente `CPL2_IPC_DIR` ne indica un'altra: due programmi si trovano
solo se usano la stessa. È utile per le prove, che così non incontrano i server veri. La cartella deve essere privata, se no l'errore è `the directory must be private to the user`.

Ogni programma dell'utente può quindi chiamare tutti i metodi non `local` di un oggetto offerto: se un metodo cancella dei dati, chiunque fra questi lo può chiamare.

## 12. `verify`

Mentre un programma aspetta, un altro può chiamare qualunque metodo dei suoi oggetti. Per `verify` quindi `ipc.Serve` e ogni chiamata su un `Proxy` sono codice sconosciuto: dopo, non
sa più niente di variabili del modulo, attributi, contenitori e file.

```cpl2 file=controllo.cpl
import ipc

var int! n := 1

proc aspetta()
  n := 1
  var int! mio := 1
  ipc.Serve(0)
  assert mio = 1                           -- una variabile locale non la cambia nessuno
  assert n = 1
end

proc collega()
  var ipc.Proxy! c := ipc.Object("conto")  -- e se è nil?
end
```

`./cpl2-verify --all controllo.pcd`:

```output verify=controllo.cpl
controllo:9: assert proved
controllo:10: assert not proved
  possible counterexample: n = 0
controllo:14: type of c not proved
  found nil, expected ipc.Proxy!
verify: 1 proved, 0 refuted, 2 not proved
```

Per `multithread` e `threads` c'è l'obbligo `pre of ipc.Register`: che `threads` sia almeno 1 e che l'oggetto sia `const`. Che i metodi usino solo variabili `shared` non si controlla.

Gli argomenti di una chiamata su un `Proxy` non si controllano, perché `verify` non sa quale classe c'è dall'altra parte, e il risultato può essere qualunque valore. Conviene metterlo in una
variabile con un tipo: `var int! saldo := c.Saldo()`. `elaborate` non esegue un programma che usa `ipc`, se non con `--run`.

## 13. Quanto costa, e quando usarlo

Una chiamata piccola fra due programmi dura circa 70 milionesimi di secondo, più di mille volte una chiamata normale. Quindi:

- conviene per metodi che fanno un lavoro molto più lungo di così;
- con `multithread` o `threads` ogni chiamata costa circa 20 milionesimi di secondo in più;
- è meglio una chiamata con un array di 1000 elementi che 1000 chiamate con un elemento;
- argomenti grandi costano di più: si scrivono, si spediscono e si rileggono.

| serve | si usa |
|---|---|
| chiamare metodi fra programmi cpl2 della stessa macchina | `ipc` |
| parlare con un'altra macchina o con programmi non cpl2 | `socket` |
| conservare dei dati fra un'esecuzione e l'altra | un file, con `Save` e `Retrieve` |

## 14. Dal vecchio cpl

| vecchio cpl | cpl2 |
|---|---|
| `ipc.Register(nome, oggetto, multithread)` | `ipc.Register(nome, oggetto, multithread := true)`; il terzo parametro è il gruppo, e l'oggetto deve essere `const`. `nil` se il nome è occupato |
| le chiamate si servivano da sole, mentre il programma aspettava i messaggi delle finestre | `ipc.Serve()` |
| `ipc.Object(nome, server, activate)` | `ipc.Object(nome, server, timeout := 0)`; il terzo parametro è il tempo massimo |
| `ipc.Servers(server)` | `ipc.Servers(server, group)` |
| anche altre macchine | per ora solo questa |

`activate`, che faceva avviare un programma sull'altra macchina, non c'è: sarebbe un modo per far eseguire comandi da fuori.

## 15. Tutte le operazioni e gli errori

| | risultato |
|---|---|
| `ipc.Register(name, obj, group := "", multithread, threads)` | `ipc.Server`, `nil` se il nome è occupato |
| `ipc.Object(name, server, timeout := 0)` | `ipc.Proxy`, `nil` se non c'è |
| `ipc.Servers(server, group)` | `array[str]`, in ordine alfabetico |
| `ipc.Serve(milliseconds)` | `int`: le chiamate servite |
| `s.Unregister()` | toglie il server; su uno già tolto non fa niente |
| `s.Name`, `s.Group` | `str` |

Le firme con gli esempi sono in `nativi/ipc.cpl`.

| messaggio | perché |
|---|---|
| `Register: 5 is not an instance of a class` | si offrono solo istanze |
| `Register: the name is empty`, `Register: the name is too long` | da 1 a 60 byte |
| `Register: with multithread the object must be const` | le chiamate nei thread vogliono un oggetto `const` |
| `Register: threads must be at least 1`, `Register: threads needs multithread` | `threads := 0`; `multithread := false` insieme a `threads` |
| `Object: only this machine is supported` (anche `Servers`) | `server` indica un'altra macchina |
| `Object: timeout is negative`, `Serve: milliseconds is negative` | |
| `Serve: already serving` | `ipc.Serve` dentro un metodo che si sta servendo |
| `Proxy: attributes cannot be assigned` | `c.x := 1` |
| `ipc: conto: method 'x' not found` | il metodo non c'è, è `local`, oppure è `Init` o `Done` |
| `ipc: conto: the server is closed` | il server è stato tolto o il suo programma è finito |
| `ipc: conto.Versa: timed out` | è passato il tempo di `timeout` |
| `ipc: too many nested calls` | più di 100 chiamate una dentro l'altra |
| `Versa: cannot serialize ... at argument 1` | un argomento non si può copiare; `at value` è il risultato |
| `Versa: a remote method cannot take a reference` | `c.Versa(@x)` |
| `Versa: module geo is not loaded` | chi riceve un'istanza non ha importato il modulo della classe |

Altre regole:

- niente di `ipc` è puro: non si usa in una func `pure`, né in `pre`, `post`, `assert`;
- un `Server` e un `Proxy` non si salvano con `Save` e `Clone` non li copia;
- un modulo tuo di nome `ipc.cpl` non si può importare: `import ipc` è sempre questo.

## 16. Cosa non c'è ancora

- Una chiamata che non aspetta la risposta. È quello che serve per far lavorare più programmi nello stesso momento.
- Usare un `Proxy` da un thread, anche dentro un metodo eseguito in un thread.
- Altre macchine.
- Passare un `Proxy` come argomento.
- La versione per Windows è stata provata solo con un programma che chiama se stesso.
