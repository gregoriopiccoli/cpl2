# Eventi e osservatori in cpl2

Un oggetto **avvisa** che è successo qualcosa, e altri reagiscono, senza che lui sappia chi sono. Chi avvisa dichiara un `event` e lo
chiama; chi reagisce scrive `observer` nella firma di una sua proc. È il pattern *observer*, con in più quello che `verify` sa
controllare: che cosa un osservatore può modificare.

Ogni blocco ```` ```cpl2 ```` è un programma intero, seguito dal suo output con `./cpl2 -c`. Nei messaggi `m` è il nome del
modulo. I contratti (`pre`, invarianti) si controllano con `-c` o `--contracts`.

## 1. Il primo esempio

```cpl2
class Termometro
  var int! gradi := 0
  event cambiato(int! nuovo)
  proc imposta(int! g)
    gradi := g
    cambiato(g)
  end
end

class Pannello
  var str! nome
  var Termometro t
  proc Init(Termometro! x, str! n)
    nome := n
    t := x
  end
  proc aggiorna(int! v) observer t.cambiato
    ? nome, ": ", v
  end
end

var Termometro! fuori := Termometro()
var Pannello! sala := Pannello(fuori, "sala")
var Pannello! atrio := Pannello(fuori, "atrio")
fuori.imposta(18)
sala.t := nil
fuori.imposta(21)
```

```output
sala: 18
atrio: 18
atrio: 21
```

- `event cambiato(int! nuovo)` è una procedura **senza corpo**: il corpo è "chiama tutti gli osservatori".
- `cambiato(g)` la chiama, cioè **emette** l'evento.
- `observer t.cambiato` dice che `aggiorna` gira quando l'oggetto che sta in `t` emette `cambiato`.

Non c'è niente da registrare: **il collegamento è la variabile**. Assegnare `t` collega, assegnare un altro oggetto sposta il collegamento,
assegnare `nil` lo toglie.

## 2. L'evento

```text
event nome(parametri) [modifies lista] [condizione >>] [until condizione]
```

Si dichiara in una classe o in un modulo. È un membro come i metodi: si eredita, e il suo nome non si può assegnare. I parametri possono
avere un default e passare per riferimento (`@`); non possono essere variadici, e un evento non ha parametri di tipo.

**Emette solo chi lo dichiara**: il codice che gira sulla stessa istanza (anche i metodi di una derivata), o quello del modulo. Da fuori
è un errore: chi osserva può fidarsi che l'avviso sia vero.

```cpl2
class Termometro
  event cambiato(int! nuovo)
end
var Termometro! t := Termometro()
try
  t.cambiato(5)
catch (error e)
  ? e.Message()
end
```

```output
event cambiato can be emitted only by m.Termometro
```

Gli osservatori girano **uno alla volta, subito**, nell'ordine in cui si sono collegati; quando hanno finito l'emissione ritorna. Senza
osservatori non succede niente. Girano quelli collegati quando l'emissione comincia, tranne chi nel frattempo si è scollegato; chi si
collega durante l'emissione aspetta la prossima.

### 2.1 Una risposta: i parametri `@` e `until`

Con un parametro `@` un osservatore risponde a chi emette. Con `until` gli altri non girano più appena la condizione è vera, come il
blocco del "bubble" in HTML:

```cpl2
class Finestra
  event chiusura(bool!@ annulla := false) until annulla
  proc chiudi()
    var bool! no := false
    chiusura(@no)
    if no
      ? "resta aperta"
    else
      ? "chiusa"
    end
  end
end

class Editor
  var Finestra w
  var str! nome := ""
  var bool! salvato := false
  proc chiede(bool!@ no) observer w.chiusura
    ? nome, " risponde"
    if not salvato
      no := true
    end
  end
end

var Finestra! w := Finestra()
var Editor! a := Editor()
var Editor! b := Editor()
a.nome := "a"
b.nome := "b"
a.w := w
b.w := w
w.chiudi()
a.salvato := true
b.salvato := true
w.chiudi()
```

```output
a risponde
resta aperta
a risponde
b risponde
chiusa
```

La condizione si valuta **dopo ogni osservatore**, vede i parametri dell'evento e i nomi di chi emette, e può chiamare solo funzioni `pure`.

Due avvertenze:

- **senza `until` un osservatore può cancellare la risposta di quello prima** (`no := false`): se basta un solo "no", serve `until`;
- con `until` conta chi si è collegato per primo, cioè l'ordine delle assegnazioni. Va bene dove basta una risposta qualunque, non per dare
  una precedenza.

### 2.2 `modifies`: che cosa possono cambiare gli osservatori

`modifies` nomina quello che gli osservatori possono modificare **di chi emette**: suoi attributi (`this.x`, o `this` per tutti) e
variabili del suo modulo. `modifies nil` vuol dire niente. Di se stesso un osservatore cambia quello che vuole.

L'interprete non la controlla: la usa `verify` (sezione 6). Senza `modifies` un osservatore può fare di tutto.

### 2.3 Il `pre`

La freccia dopo i parametri è il `pre` dell'evento: quello che chi emette garantisce. Un errore è sulla riga della **dichiarazione**
dell'evento.

```cpl2
class Termometro
  var int! gradi := 0
  event cambiato(int! nuovo) modifies nil nuovo = gradi >>
  proc imposta(int! g)
    gradi := g
    cambiato(g)
  end
  proc sbaglia(int! g)
    cambiato(g + 1)
  end
end
var Termometro! t := Termometro()
t.imposta(5)
try
  t.sbaglia(5)
catch (error e)
  ? e.Line(), ": ", e.Message()
end
```

```output
3: pre: nuovo = gradi
```

Si controlla prima del primo osservatore, anche se non ce ne sono, e **di nuovo dopo ognuno** (non se `until` ha fermato il giro): il
prossimo deve trovarlo vero come il primo. Un evento non ha `post`: senza osservatori nessuno lo garantirebbe.

Con gli invarianti di classe c'è un controllo in più: devono valere **quando si emette**, perché un osservatore può chiamare l'oggetto.

## 3. L'osservatore

`observer variabile.evento` va dopo i parametri e gli altri modificatori di una **proc**; in una classe la variabile è un **attributo**
dichiarato con il tipo di una classe, proprio o ereditato. Una proc osserva un solo evento; più proc possono osservare lo stesso, e girano
nell'ordine in cui sono scritte.

I tipi dei parametri devono accettare quello che l'evento passa, e un `@` resta un `@`; i nomi sono liberi. **Gli ultimi parametri si
possono tralasciare**, se non servono; uno in più deve avere un default.

```cpl2
class Conto
  var int! saldo := 0
  event movimento(int! importo, str! causale)
  proc versa(int! n)
    saldo := saldo + n
    movimento(n, "versamento")
  end
end
class Registro
  var Conto c
  var int! quanti := 0
  proc conta() observer c.movimento
    quanti := quanti + 1
  end
  proc scrivi(int! importo, str! causale) observer c.movimento
    ? quanti, " ", causale, " ", importo, " saldo ", c.saldo
  end
end
class Silenzioso(Registro)
  proc scrivi(int! importo, str! causale)
  end
end
var Conto! c := Conto()
var Registro! r := Registro()
r.c := c
var Silenzioso! s := Silenzioso()
s.c := c
c.versa(10)
c.versa(5)
? s.quanti
```

```output
1 versamento 10 saldo 10
2 versamento 5 saldo 15
2
```

Una derivata eredita gli osservatori. Se ridefinisce il metodo gira il suo, e `observer` non si ripete.

Gli errori di dichiarazione si vedono quando la classe si chiude, prima di usarla:

```text
class m.P: a cannot observe t.cambiata: m.T has no event cambiata
class m.P: a cannot observe t.cambiato: the type of t is any, not a class
class m.P: a cannot observe t.cambiato: parameter v is str!, the event gives int!
class m.P: a cannot observe t.chiede: parameter r is by value, not by reference
```

### 3.1 Nel modulo

Anche una proc del modulo può osservare: una variabile del modulo, o un evento di un modulo importato (`observer orologio.scocca` dopo
`import orologio`).

```cpl2
class Sensore
  event letto(int! v)
  proc leggi(int! v)
    letto(v)
  end
end
var Sensore! s := Sensore()
proc stampa(int! v) observer s.letto
  ? "letto ", v
end
s.leggi(3)
s := Sensore()
s.leggi(4)
```

```output
letto 3
letto 4
```

La variabile va dichiarata prima della proc. Se contiene già un oggetto il collegamento avviene subito.

### 3.2 La variabile osservata

Assegnarla collega, quindi si può assegnare in tutti i modi normali, ma non passare con `@` né usare come variabile di un ciclo: sono
errori a runtime. Una variabile o un attributo `const` si osserva come gli altri.

In `Init` conviene assegnarla **per ultima**: da quel momento l'oggetto può essere chiamato, e gli altri attributi devono essere pronti.

Un evento che parte da solo, a tempo, è `elapsed` di un `time.Timer`: `docs/moduli in cpl2.md` 4.11.

## 4. Quanto vive un collegamento

**L'oggetto osservato tiene vivi i suoi osservatori.** Un pannello che nessuna variabile nomina continua a girare finché esiste il
termometro; quando il termometro sparisce, spariscono insieme. Per togliere un osservatore si mette a `nil` il suo attributo: aspettare che
"nessuno lo usi più" non basta.

- `Clone()` di un osservatore osserva da solo; la copia dell'oggetto osservato non ha osservatori, tranne quelli copiati insieme a lei;
- `Save` non scrive i collegamenti: `Retrieve` li rifà, perché rilegge gli attributi.

## 5. Errori, rientranza, decoratori

**Un errore in un osservatore arriva a chi emette**, e gli osservatori dopo non girano. Chi vuole andare avanti mette l'emissione in un
`try`:

```cpl2
class T
  event e()
  proc fai()
    try
      e()
    catch (error x)
      ? "preso: ", x.Message()
    end
  end
end
class P
  var T t
  proc a() observer t.e
    raise("no")
  end
  proc b() observer t.e
    ? "mai"
  end
end
var T! t := T()
var P! p := P()
p.t := t
t.fai()
```

```output
preso: no
```

**Un osservatore può far emettere di nuovo lo stesso evento** (per esempio `t.imposta(...)` in un osservatore di `t.cambiato`): è una
ricorsione come le altre, e senza una condizione che la fermi non finisce.

**Un evento non passa da un delegato.** `class C <I>` con `I` che ha un evento deve dichiararlo. Un decoratore osserva il suo delegato ed
emette un evento suo; è anche il modo di far salire un avviso al contenitore:

```cpl2
class Pulsante
  event premuto(int! volte)
  proc premi()
    premuto(1)
  end
end
class Doppio <Pulsante>
  var Pulsante! p delegate
  event premuto(int! volte)
  proc Init(Pulsante! x)
    p := x
  end
  proc sale(int! n) observer p.premuto
    premuto(n * 2)
  end
end
var Pulsante! d := Doppio(Doppio(Pulsante()))
proc mostra(int! n) observer d.premuto
  ? n
end
d.premi()
```

```output
4
```

## 6. Che cosa dimostra `verify`

`verify` controlla ognuno contro l'evento, non contro gli altri: aggiungere un osservatore non cambia quello che si sa di chi emette.

```cpl2
class Termometro
  var int! gradi := 0
  event cambiato(int! nuovo) modifies nil nuovo = gradi >>
  proc imposta(int! g)
    gradi := g
    cambiato(g)
    assert gradi = g
  end
end
class Pannello
  var Termometro t
  var int! testo := 0
  proc aggiorna(int! v) observer t.cambiato
    assert v = t.gradi
    testo := v
  end
end
class Guasto
  var Termometro t
  proc azzera() observer t.cambiato
    t.gradi := 0
  end
end
```

```output
```

```text
$ ./cpl2-verify --all m
m:3: operand proved
m:6: pre of Termometro.cambiato proved
m:7: operand proved
m:7: assert proved assuming observers
m:9: class Termometro proved
m:13: modifies of Termometro.cambiato proved
m:14: operand proved
m:14: assert proved
m:16: pre of Termometro.cambiato at the end proved
m:17: class Pannello proved
m:20: modifies of Termometro.cambiato refuted
  error: the observer changes gradi (line 21)
m:21: modifiable proved assuming containers
m:22: pre of Termometro.cambiato at the end not proved
  possible counterexample: this.t = <other value>
m:23: class Guasto proved
verify: 12 proved (1 assuming containers, 1 assuming observers), 1 refuted, 1 not proved
```

- **chi osserva**: `modifies of T.e`, sulla sua riga, dice se cambia qualcosa che l'evento non permette, comprese le funzioni che chiama.
  Il `pre` dell'evento è un'**ipotesi** all'inizio del corpo (per questo `v = t.gradi` è dimostrato) e un obbligo alla fine: `pre of T.e
  at the end`. Se ha un `pre` suo, deve seguire da quello dell'evento: `pre of P.a when observing T.e`;
- **chi emette**: `emission of T.e` (può farlo?), `pre of T.e`, e `invariant of T`;
- **dopo l'emissione** restano noti gli attributi di chi emette e le variabili del modulo che `modifies` non nomina. Un parametro `@` ha un
  valore qualunque. Senza `modifies` non resta niente;
- se un osservatore letto non mantiene la clausola, quello che si dimostra grazie a lei è `proved assuming observers`: vale solo se gli
  osservatori si comportano bene. Qui `Guasto` rompe l'evento.

Un osservatore chiamato a mano (`p.aggiorna(3)`) è una chiamata normale, ma il `pre` dell'evento si controlla anche lì, se c'è un oggetto
osservato.

## 7. Cosa non c'è ancora

- Osservare una classe invece di una variabile (`observer Voce.premuta`, con il collegamento a mano), per molti oggetti creati durante il
  programma: oggi serve un osservatore per ognuno.
- Collegamenti che non tengono vivo l'osservatore, e un ordine scelto dal programma.
- Eventi generici, variadici, `local`, `pure`.
- Emettere un evento nella coda di un ciclo di eventi: gli osservatori girano sempre subito.
- In `verify`: il `pre` di un evento di un altro modulo e di una classe generica, gli osservatori di moduli che non legge, l'ipotesi che la
  condizione di `until` sia falsa all'inizio di un osservatore.
