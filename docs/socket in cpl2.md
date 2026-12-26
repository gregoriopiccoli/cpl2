# I socket in cpl2

Un **socket** è il capo di una connessione fra due programmi, sulla stessa macchina o attraverso la rete. Quello che si scrive da una parte si
legge dall'altra. Il modulo nativo `socket` usa TCP con indirizzi IPv4: i dati arrivano tutti e nell'ordine, oppure la connessione risulta interrotta.

Se tutti e due i programmi sono scritti in cpl2 e girano sulla stessa macchina, di solito è più comodo il modulo `ipc` (`docs/ipc in cpl2.md`),
che chiama direttamente i metodi degli oggetti. I socket servono per parlare con un'altra macchina, o con programmi scritti in altri linguaggi.

Ogni blocco `cpl2` è un programma intero e il blocco `output` che lo segue è quello che stampa con `./interpreter -c`. Quando l'esempio è
fatto di più programmi, ogni blocco ha il nome del suo file. Per provarli si aprono due finestre: prima si avvia chi ascolta, poi chi chiama.

## Indice

1. Due programmi che si parlano
2. I quattro stati
3. Che cosa può non riuscire
4. Messaggi: `Send` e `Recv`
5. Testo libero: `Write`, `ReadLine`, `Read`, `ReadAll`
6. Come finisce una connessione
7. Non aspettare per sempre: `SetTimeout`
8. Spedire valori e oggetti
9. Più clienti
10. Chi può chiamare
11. `verify`
12. Tutte le operazioni
13. Errori
14. Cosa non c'è ancora

---

## 1. Due programmi che si parlano

Un programma **ascolta** su una porta, un numero da 1 a 65535 che lo distingue dagli altri programmi della macchina. L'altro **chiama** quella porta.

`server.cpl`:

```cpl2 file=server.cpl
import socket

var socket.Socket! s := socket.Socket()
if not s.Bind(50001) or not s.Listen()
  raise("non posso ascoltare: " + s.Error)
end
var socket.Socket c := s.Accept()          -- si ferma qui finché qualcuno chiama
if c <> nil
  var str m := c.Recv()
  while m <> nil                           -- nil: il cliente ha chiuso
    ? "ricevuto: ", m
    c.Send("hai detto " + m.Upper())
    m := c.Recv()
  end
  c.Close()
end
s.Close()
? "fine"
```

`cliente.cpl`:

```cpl2 file=cliente.cpl
import socket

var socket.Socket! c := socket.Socket()
if c.Connect("localhost", 50001)
  c.Send("ciao")
  ? c.Recv()
  c.Send("a domani")
  ? c.Recv()
  c.Close()
else
  ? "il server non risponde: ", c.Error
end
```

Il cliente stampa:

```output file=cliente.cpl
hai detto CIAO
hai detto A DOMANI
```

e il server:

```output file=server.cpl
ricevuto: ciao
ricevuto: a domani
fine
```

I passi sono sempre questi:

| chi ascolta | chi chiama |
|---|---|
| `s.Bind(porta)`: prende la porta | |
| `s.Listen()`: comincia ad accettare chiamate | |
| `c := s.Accept()`: aspetta una chiamata | `c.Connect(macchina, porta)` |
| legge e scrive **su `c`** | legge e scrive su `c` |
| `c.Close()`, poi un altro `Accept` o `s.Close()` | `c.Close()` |

Chi ascolta ha due socket: `s` riceve solo le chiamate, e `Accept` ne dà uno nuovo per parlare con chi ha chiamato.

Se il server non è avviato, il cliente stampa `il server non risponde: Connection refused`. La frase è del sistema operativo.

## 2. I quattro stati

Un socket è sempre in uno solo di quattro stati, e ogni operazione vale solo in quello giusto:

| stato | ci si arriva con | che cosa si può fare |
|---|---|---|
| `Closed` | `socket.Socket()`, `Close()` | `Bind`, `Connect` |
| `Bound` | `Bind` | `Listen` |
| `Listening` | `Listen` | `Accept` |
| `Connected` | `Connect`, `Accept` | `Send`, `Recv`, `Write`, `ReadLine`, `Read`, `ReadAll` |

`Close()` e `SetTimeout` si possono usare sempre. Dopo `Close()` lo stesso socket si può usare di nuovo.

Lo stato si legge con il punto, e vale anche come tipo, con `state` e con `switch state` (`docs/stati nelle classi.md`):

```cpl2
import socket

func str descrivi(socket.Socket! s)
  switch state s
    case Closed
      result := "chiuso"
    case Bound, Listening
      result := "di chi ascolta"
    case Connected
      result := "connesso"
  end
end

proc saluta(socket.Socket.Connected! c)    -- accetta solo un socket connesso
  c.Send("ciao")
end

var socket.Socket! s := socket.Socket()
? s.Closed, " ", descrivi(s)
s.Bind(0)                                  -- 0: una porta libera, scelta dal sistema
s.Listen()
state s.Listening                          -- come un assert: se non è vero, errore
? descrivi(s), " ", s.Port > 0

var socket.Socket! c := socket.Socket()
c.Connect("localhost", s.Port)
var socket.Socket a := s.Accept()
saluta(c)
? descrivi(c), " ", a.Recv(), " ", is(c, socket.Socket.Connected)
```
```output
true chiuso
di chi ascolta true
connesso ciao true
```

Un programma solo può tenere tutti e due i capi, come qui: `Connect` riesce appena l'altro socket è in `Listen`, senza aspettare `Accept`.
Negli esempi che seguono si usa spesso, perché bastano a eseguirli da soli.

## 3. Che cosa può non riuscire

Ci sono due specie di problemi, e si trattano in modo diverso.

- **Un errore del programma**, come leggere da un socket chiuso o dare una porta che non esiste, è un errore a runtime e ferma il programma.
- **Quello che dipende dalla rete** (nessuno ascolta, la porta è occupata, l'altro si è spento) può succedere anche a un programma giusto.
  L'operazione dà `false` o `nil`, e `s.Error` dice perché.

```cpl2
import socket

var socket.Socket! c := socket.Socket()
? c.Connect("localhost", 1), " ", c.Error <> "", " ", c.Closed
try
  c.Send("ciao")
catch (error e)
  ? e.Line(), ": ", e.Message()
end
```
```output
false true true
6: Send: the socket is not connected
```

| operazione | se non riesce |
|---|---|
| `Bind`, `Connect` | `false`, e il socket resta `Closed` |
| `Listen` | `false`, e il socket resta `Bound` |
| `Send`, `Write` | `false` |
| `Accept` | `nil` |
| `Recv`, `ReadLine`, `Read`, `ReadAll` | `nil` |

**Il risultato va sempre guardato.** Un `s.Bind(50001)` scritto da solo, con la porta occupata, non si vede: l'errore arriva alla riga dopo,
`Listen: the socket is not bound`. `verify` segnala questi casi (sezione 11).

## 4. Messaggi: `Send` e `Recv`

TCP porta una fila di byte, senza divisioni: due scritture possono arrivare insieme, una sola può arrivare a pezzi. `Send` e `Recv` ci mettono i
confini. `Send` aggiunge in fondo un byte 0, e `Recv` dà sempre un messaggio intero, comunque siano arrivati i byte.

```cpl2
import socket

var socket.Socket! s := socket.Socket(), c := socket.Socket()
s.Bind(0)
s.Listen()
c.Connect("localhost", s.Port)
var socket.Socket a := s.Accept()

c.Send("uno")
c.Send("")                                 -- anche un messaggio vuoto è un messaggio
c.Send("perché no" + Chr(10) + "su due righe")
? "[", a.Recv(), "] [", a.Recv(), "]"
? a.Recv()
c.Send("un messaggio lungo")
c.Send("dopo")
? a.Recv(12), "| ", a.Recv()               -- al massimo 12 caratteri: il resto si perde
```
```output
[uno] []
perché no
su due righe
un messaggio| dopo
```

- Il testo non può contenere il carattere 0: `Send: the text contains a 0 character`.
- Un messaggio può arrivare a 16 MB. Oltre, `Recv` è un errore (`Recv: the message is too long`): se no chi sta dall'altra parte potrebbe riempire la memoria.
- `Send` dà `true` quando il testo è stato spedito, non quando l'altro l'ha letto. Se serve saperlo, l'altro deve rispondere.
- Sono gli stessi messaggi del vecchio cpl.

## 5. Testo libero: `Write`, `ReadLine`, `Read`, `ReadAll`

I programmi scritti in altri linguaggi di solito non usano il byte 0. Con questi metodi le divisioni le decide il programma:

| | che cosa fa |
|---|---|
| `Write(testo)` | spedisce il testo e un a capo (`Chr(10)`) |
| `Write(testo, false)` | spedisce il testo com'è |
| `ReadLine()` | una riga, senza il fine riga (`\n` o `\r\n`); l'ultima può non averlo |
| `Read(n)` | `n` **byte**; meno solo se la connessione finisce prima |
| `ReadAll()` | tutto, finché l'altro chiude |

Una lettera accentata occupa due byte: con `Read` si contano i byte, non i caratteri.

Un piccolo server web, `web.cpl`. Il browser spedisce alcune righe e poi una riga vuota; la risposta ha la stessa forma:

```cpl2 file=web.cpl
import socket

func str! pagina(str! richiesta)
  result := "<h1>Ciao da cpl2</h1><p>Hai chiesto: " + richiesta + "</p>"
end

var str! aCapo := Chr(13) + Chr(10)
var socket.Socket! s := socket.Socket()
if not s.Bind(8080) or not s.Listen(10)
  raise(s.Error)
end
for int i := 1 to 2                        -- due richieste, poi finisce
  var socket.Socket c := s.Accept()
  if c <> nil
    c.SetTimeout(5000)
    var str prima := c.ReadLine()          -- "GET /prova HTTP/1.1"
    var str riga := prima
    while riga <> nil and riga <> ""
      riga := c.ReadLine()
    end
    if prima <> nil
      ? prima
      c.Write("HTTP/1.1 200 OK" + aCapo + "Content-Type: text/html; charset=utf-8" + aCapo + "Connection: close" + aCapo + aCapo, false)
      c.Write(pagina(prima), false)
    end
    c.Close()
  end
end
```

Aprendo `http://localhost:8080/prova` nel browser si vede la pagina, e il server stampa `GET /prova HTTP/1.1`. È solo un esempio: un vero server web deve
anche trasformare i caratteri `<` e `&` di quello che riceve prima di rimetterlo nella pagina.

## 6. Come finisce una connessione

Quando l'altro chiude, quello che aveva già spedito arriva lo stesso. Dopo, le letture danno `nil`.

```cpl2
import socket

var socket.Socket! s := socket.Socket(), c := socket.Socket()
s.Bind(0)
s.Listen()
c.Connect("localhost", s.Port)
var socket.Socket a := s.Accept()

c.Send("ultimo")
c.Write("a metà", false)                   -- un messaggio senza la sua fine
c.Close()
? a.Recv()
? a.Recv(), " (", a.Error, ")"
? a.Recv(), " (", a.Error, ")"
? a.Connected
```
```output
ultimo
nil (the connection was closed in the middle of a message)
nil ()
true
```

Una lettura che dà `nil` può quindi voler dire tre cose:

| `s.TimedOut` | `s.Error` | che cosa è successo |
|---|---|---|
| `false` | `""` | l'altro ha chiuso, e non c'è più niente da leggere |
| `false` | un testo | la connessione si è interrotta, o è finita a metà di un messaggio |
| `true` | `timed out` | il tempo è scaduto (sezione 7) |

`Error` e `TimedOut` parlano sempre dell'ultima operazione.

Il socket resta `Connected` anche quando l'altro ha chiuso, perché potrebbe esserci ancora qualcosa da leggere. Che la connessione è finita si vede
dalla lettura, non dallo stato. Va chiuso anche da questa parte.

Un socket dimenticato aperto si chiude da solo quando nessuno lo può più raggiungere, e comunque alla fine del programma. Non si sa però quando:
finché è aperto l'altro continua ad aspettare, quindi è meglio scrivere `Close()`.

## 7. Non aspettare per sempre: `SetTimeout`

`Accept`, `Connect`, le letture e le scritture aspettano finché serve. `s.SetTimeout(millisecondi)` mette un limite a ogni operazione; `0` lo toglie.
Un socket dato da `Accept` ha lo stesso limite di quello che ascolta.

```cpl2
import socket

var socket.Socket! s := socket.Socket(), c := socket.Socket()
s.SetTimeout(50)
s.Bind(0)
s.Listen()
? s.Accept(), " ", s.TimedOut, " ", s.Error

c.Connect("localhost", s.Port)
var socket.Socket a := s.Accept()
c.Write("mezzo mess", false)
? a.Recv(), " ", a.TimedOut                -- il messaggio non è finito
c.Send("aggio")
? a.Recv(), " ", a.TimedOut                -- niente è andato perso
```
```output
nil true timed out
nil true
mezzo messaggio false
```

- Il limite vale per tutta l'operazione, anche se intanto arriva qualche byte.
- Una **lettura** scaduta si può ripetere: quello che era arrivato resta da parte.
- Dopo una **scrittura** scaduta la connessione non si usa più, perché l'altro ha ricevuto solo un pezzo del testo. Le operazioni seguenti danno
  `false` o `nil`, con `Error` uguale a `the connection was interrupted`.
- La ricerca di un nome (`Connect("server.ditta.it", ...)`) non rispetta il limite: la fa il sistema. Con un indirizzo il problema non c'è.

Un server che parla con programmi non suoi deve sempre mettere un limite: se no basta un cliente che chiama e tace per fermarlo.

## 8. Spedire valori e oggetti

Un socket porta testo. Per spedire un array o un oggetto lo si scrive prima in un file in memoria con `Save`, e di là si rilegge con `Retrieve`
(`docs/moduli in cpl2.md` 4.2):

```cpl2
import socket
import file

class Ordine
  var str cliente
  var array[int]! pezzi := []
end

proc spedisci(socket.Socket.Connected! c, any v)
  var file.MemFile! f := file.MemFile()
  f.Save(v)
  c.Send(f.Text())
end

func any ricevi(socket.Socket.Connected! c)
  var str m := c.Recv()
  if m <> nil
    var file.MemFile! f := file.MemFile()
    f.SetText(m)
    result := f.Retrieve()
  end
end

var socket.Socket! s := socket.Socket(), c := socket.Socket()
s.Bind(0)
s.Listen()
c.Connect("localhost", s.Port)
var socket.Socket a := s.Accept()

var Ordine! o := Ordine()
o.cliente := "Rossi"
o.pezzi.Append(3)
o.pezzi.Append(5)
spedisci(c, o)
var any r := ricevi(a)
? r.cliente, " ", r.pezzi, " ", r = o      -- una copia, non lo stesso oggetto
```
```output
Rossi [3,5] false
```

**Attenzione:** `Retrieve` crea oggetti delle classi nominate nel testo e, se serve, carica ed esegue i loro moduli. Va usato solo con chi si conosce. Fra
due programmi cpl2 sulla stessa macchina è meglio `ipc`, che non carica mai un modulo per un messaggio.

## 9. Più clienti

Il programma fa una cosa alla volta: mentre serve un cliente, gli altri aspettano in fila. `Listen(conn)` dice quanti possono aspettare; oltre, la
chiamata può essere rifiutata o restare in attesa, secondo il sistema.

Quando le domande sono corte la soluzione più semplice è una connessione per domanda: accettare, rispondere, chiudere. `orario.cpl`:

```cpl2 file=orario.cpl
import socket
import time

var socket.Socket! s := socket.Socket()
if not s.Bind(50002) or not s.Listen(20)
  raise(s.Error)
end
s.SetTimeout(2000)                         -- vale anche per i socket dati da Accept
var int! serviti := 0
var socket.Socket c := s.Accept()
while c <> nil                             -- finisce dopo due secondi senza chiamate
  var str m := c.Recv()
  if m = "data"
    c.Send(Str(time.Date()))
    serviti := serviti + 1
  elseif m <> nil
    c.Send("non capisco: " + m)
  end
  c.Close()
  c := s.Accept()
end
? "serviti: ", serviti
```

`chiede.cpl`:

```cpl2 file=chiede.cpl
import socket

func str domanda(str! testo)
  var socket.Socket! c := socket.Socket()
  c.SetTimeout(5000)
  if c.Connect("localhost", 50002) and c.Send(testo)
    result := c.Recv()
  end
  c.Close()
end

? domanda("data") <> nil, " ", domanda("ora")
```

`chiede` stampa:

```output file=chiede.cpl
true non capisco: ora
```

e `orario`, due secondi dopo:

```output file=orario.cpl
serviti: 1
```

Aspettare più socket insieme non si può ancora (sezione 14).

## 10. Chi può chiamare

Senza altro, `Bind` ascolta **solo questa macchina**. Per farsi chiamare dalla rete bisogna scriverlo:

```
s.Bind(50001, "0.0.0.0")                   -- da qualunque macchina
s.Bind(50001, "192.168.1.10")              -- solo dalla rete di quell'indirizzo della macchina
```

Allora valgono tre avvertenze:

- **Chiunque raggiunga la porta può chiamare.** Chi è, e che cosa può fare, lo deve controllare il programma. `c.Addr` è l'indirizzo di chi chiama, ma da
  solo non è una prova di identità.
- **Quello che passa non è cifrato.** Parole d'ordine e dati riservati si leggono lungo la strada.
- **Il testo ricevuto può essere qualunque cosa.** Va controllato prima di usarlo, per esempio come nome di un file.

Le porte sotto la 1024 di solito sono riservate all'amministratore. Un firewall può bloccare le chiamate dalle altre macchine anche con `"0.0.0.0"`.

Tre funzioni riguardano i nomi delle macchine: `socket.GetHost()` è il nome di questa, `socket.GetHostByName(nome)` l'indirizzo di una macchina e
`socket.GetHostByAddr(indirizzo)` il suo nome. Danno `nil` se non lo trovano.

## 11. `verify`

`verify` segue lo stato di ogni socket e controlla, senza eseguire il programma, che ogni operazione sia fatta in quello giusto:

```cpl2 file=controllo.cpl
import socket

proc sbagliata()
  var socket.Socket! s := socket.Socket()
  s.Bind(50001)
  s.Listen()                               -- e se Bind non è riuscita?
end

proc giusta()
  var socket.Socket! s := socket.Socket()
  if s.Bind(50001) and s.Listen()
    assert s.Listening
  end
  s.Close()
end
```

`./verify --all controllo.pcd`:

```output verify=controllo.cpl
controllo:5: pre of Socket.Bind proved
controllo:6: pre of Socket.Listen not proved
controllo:11: pre of Socket.Bind proved
controllo:11: pre of Socket.Listen proved
controllo:12: assert proved
verify: 4 proved, 0 refuted, 1 not proved
```

Una `if s.Connected`, una `state s.Connected` o un parametro di tipo `socket.Socket.Connected!` bastano a fargli sapere lo stato. In un ciclo che chiude
altri socket serve anche `invariant s.Listening`. I particolari sono in `docs/verify in cpl2.md` 5.4.

## 12. Tutte le operazioni

| | risultato | serve lo stato |
|---|---|---|
| `Bind(port := 50001, address := "127.0.0.1")` | `bool` | `Closed` |
| `Listen(conn := 1)` | `bool` | `Bound` |
| `Accept()` | `Socket` o `nil` | `Listening` |
| `Connect(server, port := 50001)` | `bool` | `Closed` |
| `Send(data)` | `bool` | `Connected` |
| `Recv(len)` | `str` o `nil` | `Connected` |
| `Write(text := "", newline := true)` | `bool` | `Connected` |
| `ReadLine()`, `Read(count)`, `ReadAll()` | `str` o `nil` | `Connected` |
| `Close()` | | qualunque |
| `SetTimeout(milliseconds)` | | qualunque |
| `s.TimedOut` | `bool` | qualunque |
| `s.Error` | `str`: `""` se l'ultima operazione è riuscita | qualunque |
| `s.Addr` | l'indirizzo dell'altro, `""` se non connesso | qualunque |
| `s.Port` | la porta di questo lato, `0` se chiuso | qualunque |
| `s.Closed`, `s.Bound`, `s.Listening`, `s.Connected` | `bool` | qualunque |

Le stesse firme, con un esempio e un errore per ognuna, sono in `nativi/socket.cpl`.

Altre regole:

- nessuna di queste operazioni è pura: non si usano in una func `pure`, né in `pre`, `post`, `assert`;
- un socket non si salva con `Save`, e `Clone` non lo copia: la copia di un array contiene gli stessi socket;
- un modulo tuo di nome `socket.cpl` non si può importare: `import socket` è sempre questo.

## 13. Errori

Gli errori a runtime, cioè gli errori del programma:

| messaggio | perché |
|---|---|
| `Send: the socket is not connected` (anche `Recv`, `Write`, `ReadLine`, `Read`, `ReadAll`) | il socket non è `Connected` |
| `Listen: the socket is not bound` | manca `Bind`, o non è riuscita |
| `Accept: the socket is not listening` | manca `Listen`, o non è riuscita |
| `Bind: the socket is already open` (anche `Connect`) | il socket è già in uso: prima `Close()` |
| `Bind: invalid port: 70000` | la porta va da 0 a 65535 per `Bind`, da 1 per `Connect` |
| `Send: the text contains a 0 character` | il byte 0 separa i messaggi |
| `Recv: the message is too long` | più di 16 MB |
| `SetTimeout: milliseconds is negative` | |

I testi di `s.Error` più comuni (quelli del sistema cambiano da una macchina all'altra):

| `s.Error` | perché |
|---|---|
| `Connection refused` | nessuno ascolta su quella porta |
| `Address already in use` | la porta di `Bind` è di un altro programma |
| `timed out` | è passato il tempo di `SetTimeout` |
| `the connection was closed in the middle of a message` | l'altro ha chiuso prima di finire il messaggio |
| `the connection was interrupted` | una scrittura scaduta o un messaggio troppo lungo hanno chiuso la connessione |

## 14. Cosa non c'è ancora

- Aspettare più socket insieme, e servire più clienti nello stesso momento.
- Connessioni cifrate, indirizzi IPv6, UDP.
- Un tempo massimo per la ricerca del nome di una macchina.
- Dati binari: i metodi leggono e scrivono testo.
- La versione per Windows è scritta ma non è ancora stata provata.
