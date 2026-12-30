# Finestre e controlli a caratteri: la libreria `tui`

Con `import tui` un programma mostra finestre con campi, pulsanti ed elenchi nel terminale. La libreria è scritta tutta in
cpl2, in `lib/tui.cpl`, sopra il modulo nativo `term` (`docs/term in cpl2.md`): si può leggere, e chi vuole un controllo che
manca lo scrive nello stesso modo.

Tre programmi completi sono `docs/orologio con tui.cpl`, `docs/commander con tui.cpl`, un gestore di file a due pannelli, e `docs/editor con tui.cpl`, un editor di testo.

Ogni blocco `cpl2` di questo manuale è un programma intero, seguito da quello che stampa. Per poterli eseguire senza terminale
usano `tui.Play`, che manda i tasti dati e ritorna le righe dello schermo (capitolo 10); in un programma vero al suo posto c'è `tui.Run`.

## Indice

1. Una finestra
2. I controlli
3. Gli eventi
4. La disposizione
5. Il fuoco, i tasti, il mouse
6. Più finestre: `Message`, `Confirm`, `Input`, `Choose`, `Run`
7. I menu
8. Chiudere una finestra, e rifiutarsi
9. Il tempo che passa
10. Provare senza terminale: `Play`
11. Un controllo tuo
12. I colori
13. Tutti i nomi
14. Cosa non c'è ancora

## 1. Una finestra

Una finestra è una classe che deriva da `tui.Window`. In `Init` si aggiungono i controlli; quello che l'utente fa arriva con gli eventi
(`docs/eventi in cpl2.md`).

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
    tui.Message("Ciao " + nome.text)
    Close()
  end
end

proc mostra(array[str]! righe)
  for each str! r in righe
    ? r
  end
end

mostra(tui.Play(Saluto(), ["A", "d", "a"], 34, 6))
mostra(tui.Play(Saluto(), ["A", "d", "a", "tab", "enter"], 34, 7))
```

```output
                                  
      ┌─ Saluto ──────────┐       
      │ Nome Ada          │       
      │ [ OK ]            │       
      └───────────────────┘       
                                  
                                  
      ┌─ Sa┌──────────┐───┐       
      │ Nom│ Ciao Ada │   │       
      │ [ O│          │   │       
      └────│ [ OK ]   │───┘       
           └──────────┘           
                                  
```

Nel programma vero l'ultima parte è una riga sola:

```
tui.Run(Saluto())
```

`Run` apre il terminale, mostra la finestra, e ritorna `true` quando si chiude. Il terminale torna com'era in ogni caso, anche se un
osservatore finisce con un errore, che poi arriva a chi ha chiamato `Run`. Se il terminale non si può aprire (l'uscita è un file,
per esempio) ritorna `false`, e il motivo è in `term.Error()`. Quello che si stampa con `?` intanto compare dopo la chiusura.

La finestra si adatta a quello che contiene e sta al centro; con `grow := true` occupa tutto lo schermo.

## 2. I controlli

| controllo | cosa fa | attributi | eventi |
|---|---|---|---|
| `Label(text := "")` | un testo, anche su più righe (`Chr(10)`) | `text` | |
| `Button(text)` | un pulsante: `enter`, spazio o click | `text` | `pressed()` |
| `CheckBox(text, checked := false)` | una casella da spuntare | `text`, `checked` | `changed(checked)` |
| `Field(width := 20, text := "")` | un campo di una riga; scorre se il testo è più lungo | `text`, `pos` (il cursore) | `changed(text)` |
| `List(items := [], width := 20, height := 5)` | un elenco che scorre | `items`, `row` (la riga scelta), `styles` (lo stile di ogni riga: una lettera di `term.Style`, o `""`) | `moved(row)`, `chosen(row)` |

Il controllo `TextArea`, un testo su più righe, è al 2.1; `Canvas`, un'area con forme da spostare, al 2.2.

Gli attributi si leggono e si assegnano quando si vuole: lo schermo si ridisegna da solo dopo ogni tasto (se ne arrivano molti insieme, come da un testo incollato, dopo l'ultimo). Non serve avvisare
nessuno, e un valore fuori posto non è un errore: `row` oltre la fine di `items` vale l'ultima riga.

```cpl2
import tui

class Spesa(tui.Window)
  var tui.List! cose := tui.List(["pane", "latte", "uova", "caffè"], 12, 3)
  var tui.CheckBox! urgente := tui.CheckBox("urgente")
  proc Init()
    title := "Spesa"
    Add(cose)
    Add(urgente)
  end
  proc scelta(int! row) observer cose.chosen
    ? "scelto: ", cose.items[row]
  end
  proc fretta(bool! checked) observer urgente.changed
    ? "urgente: ", checked
  end
end

for each str! r in tui.Play(Spesa(), ["down", "down", "down", "enter", "tab", " "], 24, 6)
  ? r
end
```

```output
scelto: caffè
urgente: true
    ┌─ Spesa ──────┐    
    │ latte        │    
    │ uova         │    
    │ caffè        │    
    │ [x] urgente  │    
    └──────────────┘    
```

### 2.1 Un testo su più righe: `TextArea`

`tui.TextArea(text := "", width := 40, height := 10)` è un testo da modificare: scorre nei due versi, si seleziona, si annulla. Come `List` nasce con `grow` e `fill`.

```cpl2
import tui

class Appunti(tui.Window)
  var tui.TextArea! testo := tui.TextArea("comprare" + Chr(10) + "il pane", 16, 4)
  proc Init()
    title := "Appunti"
    Add(testo)
  end
end

var Appunti! a := Appunti()
for each str! r in tui.Play(a, ["down", "end", "enter", "e", " ", "i", "l", " ", "ctrl-v", "l", "a", "t", "t", "e"], 26, 6)
  ? r
end
? a.testo.modified, " ", a.testo.row, " ", a.testo.col
while a.testo.Undo()
end
? a.testo.text, " ", a.testo.modified
? a.testo.Find("PANE"), " ", a.testo.Selected()
```

```output
   ┌─ Appunti ────────┐   
   │ comprare         │   
   │ il pane          │   
   │ e il latte       │   
   │                  │   
   └──────────────────┘   
true 2 10
comprare
il pane false
true pane
```

| tasto | cosa fa |
|---|---|
| frecce, `home`, `end`, `pageup`, `pagedown` | muovono il cursore; con `ctrl-` le frecce ai lati vanno per parole, `home` e `end` all'inizio e alla fine del testo |
| gli stessi con `shift-`, o trascinare il mouse | selezionano |
| `ctrl-a` | seleziona tutto |
| `ctrl-c`, `ctrl-x`, `ctrl-v` | copiano, tagliano, incollano |
| `ctrl-u`, `ctrl-y` | annullano e ripetono; quello che si scrive di seguito si annulla a parole |
| `tab` | passa al controllo dopo, o scrive `tabText` se non è `""` (`Chr(9)`, o degli spazi); `shift-tab` esce sempre |

| attributo o metodo | cosa fa |
|---|---|
| `text` | tutto il testo. Assegnarlo riparte da capo: cursore all'inizio, niente da annullare |
| `modified` | `true` se il testo è diverso da quando si è assegnato `text`, o `modified := false` (dopo un salvataggio). Annullando fino a lì torna `false` |
| `lines`, `row`, `col` | le righe e il cursore, da leggere; righe e caratteri si contano da 0 |
| `MoveTo(row, col, select := false)` | sposta il cursore; con `select` allunga la selezione fin lì |
| `Insert(text)` | scrive al posto della selezione, o al cursore |
| `Selected()`, `SelectAll()`, `Copy()`, `Cut()` | la selezione |
| `Undo()`, `Redo()` | `false` se non c'è niente da annullare o ripetere |
| `Find(text, matchCase := false)` | seleziona il prossimo dopo il cursore, poi ricomincia dall'inizio; cerca dentro una riga alla volta |
| `ReplaceAll(text, replacement, matchCase := false)` | sostituisce dappertutto e dice quante volte; si annulla in un colpo solo |
| `readonly` | `true`: si legge, si seleziona e si copia, non si scrive |
| `tabSize` | ogni quante colonne si ferma una tabulazione del testo (4) |

Gli eventi sono `changed()`, dopo ogni modifica, e `moved(row, col)`. `changed` non passa il testo perché unire le righe di un testo grande a ogni tasto costa: lo si
chiede con `text` quando serve. Partono anche per i metodi (`Insert`, `Undo`...), non quando si assegna `text`.

- Gli appunti sono uno per tutto il programma, `tui.Clipboard()` e `tui.SetClipboard(testo)`, e **non** sono quelli del sistema: per quelli si usano i comandi del
  terminale (di solito `ctrl-shift-v`, e `shift` con il mouse per selezionare).
- `ctrl-c` di solito termina il programma, prima di arrivare al controllo. Perché copi si apre il terminale da sé: `term.Open(ctrl_c := true, mouse := true)`, poi `tui.Run`, poi
  `term.Close()`. `ctrl-z` sospende il programma: per questo si annulla con `ctrl-u`.
- Il testo deve essere UTF-8, e un `Chr(13)` prima di un a capo si perde: un programma che legge file `CRLF` lo rimette quando scrive.

`docs/editor con tui.cpl` è un editor completo fatto così: menu, salvataggio, ricerca, avvisi se si esce senza salvare o se il file è cambiato sul disco.

```
./cpl2 --jit "docs/editor con tui" lettera.txt
```

### 2.2 Un'area con forme da spostare: `Canvas`

`tui.Canvas(width := 40, height := 12)` è un'area di lavoro dove stanno delle forme (`tui.Shape`), piccoli disegni fatti di caratteri: si scelgono con il mouse, si
spostano, si cancellano, si collegano con delle linee (`tui.Link`). Come `List` nasce con `grow` e `fill`. L'area non ha un limite in basso e a destra: quello che
non si vede si raggiunge scorrendo.

```cpl2
import tui

class Tavolo(tui.Window)
  var tui.Canvas! area := tui.Canvas(34, 9)
  proc Init()
    title := "Tavolo"
    var tui.Shape! a := tui.Shape("ordine")
    var tui.Shape! b := tui.Shape("fattura")
    b.row := 5
    b.col := 20
    area.Load([a, b, tui.Link(a, b, "poi", "^>v<")])
    Add(area)
  end
  proc proprieta(tui.Shape! shape) observer area.opened
    var str n := tui.Input("Testo:", "Proprietà", shape.text)
    if n <> nil
      area.Checkpoint()                       -- così si annulla
      shape.text := n
    end
  end
end

-- un click sceglie, il secondo apre: al posto del testo si scrive "bolla". Poi la forma si trascina
var array[str]! tasti := ["click 2 5", "release 2 5", "click 2 5", "release 2 5", "backspace", "backspace", "backspace", "backspace",
  "backspace", "backspace", "b", "o", "l", "l", "a", "enter", "click 2 5", "drag 3 7", "release 3 7"]
for each str! r in tui.Play(Tavolo(), tasti, 38, 11)
  ? r
end
```

```output
┌─ Tavolo ───────────────────────────┐
│                                    │
│   ┌───────┐                        │
│   │ bolla │poi─┐                   │
│   └───────┘    │                   │
│                │                   │
│                │    ┌─────────┐    │
│                └───>│ fattura │    │
│                     └─────────┘    │
│                                    │
└────────────────────────────────────┘
```

| mouse e tasti | cosa fanno |
|---|---|
| click su una forma | la sceglie; con `ctrl-` o `shift-` la aggiunge alle scelte, o la toglie |
| trascinare una forma | sposta tutte quelle scelte |
| click su una forma già scelta, o `enter` | emette `opened(shape)`: è il posto per una finestra di proprietà |
| trascinare dal vuoto | sceglie tutte le forme dentro il riquadro |
| trascinare l'angolo `◢` di una forma `resizable` già scelta | ne cambia la misura; dalla tastiera `shift-` e le frecce |
| frecce, `ctrl-` e le frecce | spostano le forme scelte, di 1 o di 5; se non ce ne sono muovono il punto |
| `delete` | cancella le forme scelte, e le linee che arrivano a loro |
| `ctrl-a`, `esc` | sceglie tutto, niente |
| `ctrl-u`, `ctrl-y` | annullano e ripetono |
| rotella; con `shift-` | scorre in verticale; in orizzontale |

| attributo o metodo di `Canvas` | cosa fa |
|---|---|
| `shapes` | le forme, quelle davanti per ultime |
| `Load(shapes)` | mette altre forme e riparte da capo, senza niente da annullare |
| `Insert(shape)` | aggiunge una forma nel punto (`pointRow`, `pointCol`: l'ultimo click) e la sceglie |
| `Delete()` | cancella quelle scelte; `false` se non ce ne sono |
| `Selected()`, `Select(shape)`, `SelectAll()` | la scelta; `Select(nil)` la toglie |
| `ShapeAt(row, col)` | la forma in quel punto dell'area, o `nil` |
| `Connect()` | fa scegliere due forme, con due click o trascinando dall'una all'altra; poi parte `connected(source, target)`. `connecting` dice se si sta scegliendo |
| `Checkpoint()` | da chiamare **prima** di cambiare una forma dal programma: `Undo()` torna lì |
| `Undo()`, `Redo()`, `modified` | come in `TextArea` |
| `Text()` | tutto il disegno come testo |

Gli eventi sono `changed()`, `opened(shape)` e `connected(source, target)`. Le linee non si aggiungono da sole: è l'osservatore di `connected` che fa `Insert(tui.Link(source, target))`,
così può sceglierne il tipo o rifiutare.

**Una forma** ha `text`, `row` e `col` (l'angolo, nell'area intera), `width`, `height`, `style` (una lettera di `term.Style`), `selected`, `resizable` e `container`. Una forma `container`, come il
bordo di un sistema, sta dietro alle altre, si prende dal bordo, e spostandola porta con sé le forme che stanno tutte dentro. Per un altro disegno si deriva la classe:

```cpl2
import tui

class Attore(tui.Shape)
  proc Measure()                              -- la misura; si chiama prima di ogni disegno
    width := Max(5, text.Len)
    height := 4
  end
  func tui.Block! Draw() pure                 -- height righe larghe width colonne
    result := tui.Block()
    result.lines := tui.Center("O" + Chr(10) + "/|\" + Chr(10) + "/ \" + Chr(10) + text, Max(0, width))
    result.styles := []
  end
end

var tui.Canvas! c := tui.Canvas()
c.Insert(Attore("Mario"))
c.pointRow := 0
c.pointCol := 16
c.Insert(tui.Shape("Paga"))
c.Insert(tui.Link(c.shapes[0], c.shapes[1], "usa"))
? c.Text()
```

```output
  O             ┌──────┐
 /|\ ────usa────│ Paga │
 / \            └──────┘
Mario

```

`tui.HOLE` in un disegno è un buco: si vede quello che c'è sotto, e le linee arrivano fino al primo carattere vero. `tui.Center(testo, larghezza)` dà le righe di un testo, ognuna al centro.

**Una linea**, `tui.Link(source, target, text := "", head := "", dashed := false)`, è una forma anche lei: si sceglie, si apre, si cancella. Segue le due forme quando si spostano. `head` è la
punta verso `target`, quattro caratteri per i versi su, destra, giù e sinistra (`"^>v<"`, `"△▷▽◁"`). Fra due forme che si toccano non c'è posto e la linea non si vede; la scritta manca se coprirebbe la punta.

Dopo `Undo` e `Redo` le forme sono **altri oggetti**, uguali a quelli di allora: un programma non tenga da parte una forma, la chieda a `Selected()` o a `shapes`. Per lo stesso motivo una forma non
deve avere attributi che portano alla finestra o al `Canvas`: a ogni modifica ne verrebbe copiato tutto.

`docs/casi uso con tui.cpl` è un editor di diagrammi dei casi d'uso fatto così: attori, casi d'uso, sistemi, note, i quattro collegamenti, le proprietà, il salvataggio e l'esportazione come testo.

```
./cpl2 --jit "docs/casi uso con tui" negozio.casi
```

`docs/progetti/` è un programma in più moduli: l'albero delle attività di un progetto e il suo diagramma di Gantt, due controlli che si muovono insieme
(`./cpl2 --jit docs/progetti/progetti`).

## 3. Gli eventi

Un osservatore si scrive `proc f(...) observer attributo.evento`, con i parametri dell'evento. Quando parte, l'attributo del controllo è
già aggiornato: in `changed(text)` del campo `nome`, `nome.text` è già `text`. Assegnare un attributo dal programma non fa partire niente:
gli eventi raccontano quello che fa l'utente.

Gli osservatori possono stare anche fuori dalla finestra, in una classe che ha la finestra o il controllo in un attributo (esempio al capitolo 8).

## 4. La disposizione

Una finestra mette i controlli uno sotto l'altro. Per il resto ci sono tre contenitori, che possono stare uno dentro l'altro:

- `tui.Rows([...])`: uno sotto l'altro;
- `tui.Columns([...], gap := 1)`: uno accanto all'altro, con `gap` colonne in mezzo;
- `tui.Frame(title, [...])`: come `Rows`, dentro una cornice con un titolo.

Ogni controllo ha una misura minima (`minWidth`, `minHeight`), che calcola da solo o prende dai parametri. Lo spazio che avanza, nel verso
del contenitore, va in parti uguali a quelli con `grow := true`. Nell'altro verso un controllo è largo il minimo, o tutto lo spazio con
`fill := true`. Un elenco nasce con tutti e due; un contenitore riempie sempre l'altro verso, e cresce solo se glielo si chiede. Se lo spazio non basta si
tagliano gli ultimi.

```cpl2
import tui

var tui.Field! cerca := tui.Field(5)
cerca.grow := true
var tui.Window! w := tui.Window("Archivio")
w.grow := true                                -- tutto lo schermo
w.Add(tui.Columns([tui.Label("Cerca"), cerca, tui.Button("Vai")]))
w.Add(tui.List(["Rossi", "Verdi", "Bianchi"]))
w.Add(tui.Label("esc per uscire"))

for each str! r in tui.Play(w, ["R", "o"], 40, 8)
  ? r
end
? cerca.width
```

```output
┌─ Archivio ───────────────────────────┐
│ Cerca Ro                     [ Vai ] │
│ Rossi                                │
│ Verdi                                │
│ Bianchi                              │
│                                      │
│                                      │
└──────────────────────────────────────┘
22
```

Quando il terminale cambia dimensione la disposizione si rifà. `marginRows` e `marginCols` sono lo spazio lasciato attorno, `gap` quello fra un
controllo e l'altro: sono attributi dei contenitori.

## 5. Il fuoco, i tasti, il mouse

Un controllo alla volta ha il **fuoco**: si vede in negativo, e in un campo dal cursore. I tasti arrivano a lui; quelli che non usa passano a
chi lo contiene, fino alla finestra.

| tasto | cosa fa |
|---|---|
| `tab`, `shift-tab` | il controllo dopo, quello prima; dall'ultimo si torna al primo |
| frecce su e giù | lo stesso, fra controlli uno sotto l'altro, quando il controllo non le usa |
| frecce a sinistra e a destra | lo stesso, fra controlli uno accanto all'altro |
| `enter`, spazio | premono un pulsante, cambiano una casella, scelgono la riga di un elenco |
| `esc` | chiude la finestra |

`FocusOn(controllo)` dà il fuoco dal programma, anche a un controllo dentro un contenitore; dà `false` se il controllo non c'è o non può averlo.

Un tasto per tutta la finestra si prende ridefinendo `Key` e lasciando gli altri a `inherited`. Qui `ctrl-s` arriva prima al metodo della finestra,
poi ai controlli:

```cpl2
import tui

class Nota(tui.Window)
  var tui.Field! testo := tui.Field(16)
  proc Init()
    title := "Nota"
    Add(testo)
  end
  func bool! Key(str! key)
    if key = "ctrl-s"
      ? "salvo: ", testo.text
      result := true
    else
      result := inherited(key)
    end
  end
end

tui.Play(Nota(), ["o", "k", "ctrl-s"])
```

```output
salvo: ok
```

Con il mouse un click dà il fuoco al controllo e lo usa: preme il pulsante, cambia la casella, porta il cursore in quel punto del campo, sceglie la
riga dell'elenco. Un click sulla riga già scelta vale `enter`. La rotella scorre l'elenco. Mentre il mouse è del programma, il terminale non
lascia selezionare il testo (di solito basta tenere premuto `shift`): `tui.Run(w, mouse := false)` non lo prende.

## 6. Più finestre: `Message`, `Confirm`, `Input`, `Choose`, `Run`

Le finestre di dialogo sono chiamate che aspettano la risposta, come una func qualunque:

- `tui.Message(text, title := "", ok := "OK")` mostra un avviso;
- `tui.Confirm(text, title := "", yes := "Yes", no := "No")` dà `true` se si sceglie il primo pulsante; `esc` vale no;
- `tui.Input(text, title := "", value := "", width := 40, ok := "OK", cancel := "Cancel")` chiede un testo, partendo da `value`; `nil` con `esc` o il secondo pulsante;
- `tui.Choose(text, buttons, title := "")` mostra quanti pulsanti si vuole: `tui.Choose("Lo sostituisco?", ["Sì", "No", "Annulla"])` dà il numero di quello
  scelto, da 0, e `-1` con `esc`;
- `tui.Run(finestra)` da dentro un osservatore mostra una finestra tua sopra quella aperta, e ritorna quando si chiude.

I testi lunghi vanno a capo a 60 colonne. Solo la finestra in cima riceve tasti e click; le altre si vedono sotto.

```cpl2
import tui

class Elenco(tui.Window)
  var tui.List! nomi := tui.List(["Rossi", "Verdi", "Bianchi"], 26, 4)
  proc Init()
    title := "Clienti"
    Add(nomi)
  end
  proc cancella(int! row) observer nomi.chosen
    if tui.Confirm("Cancello " + nomi.items[row] + "?", yes := "Sì")
      nomi.items.Remove(row)
    end
  end
end

for each str! r in tui.Play(Elenco(), ["down", "enter"], 34, 7)
  ? r
end
for each str! r in tui.Play(Elenco(), ["down", "enter", "enter"], 34, 7)
  ? r
end
```

```output
  ┌─ Clienti ──────────────────┐  
  │ Ros┌─────────────────┐     │  
  │ Ver│ Cancello Verdi? │     │  
  │ Bia│                 │     │  
  │    │ [ Sì ]  [ No ]  │     │  
  └────└─────────────────┘─────┘  
                                  
  ┌─ Clienti ──────────────────┐  
  │ Rossi                      │  
  │ Bianchi                    │  
  │                            │  
  │                            │  
  └────────────────────────────┘  
                                  
```

Per una finestra che dà un risultato basta un attributo: la si crea, si chiama `Run`, si legge.

## 7. I menu

Una voce di menu è un oggetto, `tui.MenuItem(testo, tasto := "", checked)`, con l'evento `chosen()`. Le voci si raccolgono in `tui.Menu(titolo, voci)`,
dove `nil` è una riga di separazione, e i menu in `tui.MenuBar(menus)`, che di solito è il primo controllo della finestra.

```cpl2
import tui

class Lettera(tui.Window)
  var tui.MenuItem! salva := tui.MenuItem("Salva", "ctrl-s")
  var tui.MenuItem! esci := tui.MenuItem("Esci", "f10")
  var tui.MenuItem! firma := tui.MenuItem("Con la firma", checked := true)
  var tui.MenuBar! barra := tui.MenuBar([tui.Menu("File", [salva, nil, esci]), tui.Menu("Opzioni", [firma])])
  var tui.Field! testo := tui.Field(20)
  proc Init()
    title := "Lettera"
    grow := true
    Add(barra)
    Add(testo)
  end
  proc fSalva() observer salva.chosen
    ? "salvo: ", testo.text, ", firma: ", firma.checked
  end
  proc fEsci() observer esci.chosen
    Close()
  end
  proc fFirma() observer firma.chosen
    firma.checked := not firma.checked
  end
end

for each str! r in tui.Play(Lettera(), ["f9"], 32, 8)
  ? r
end
tui.Play(Lettera(), ["c", "i", "f9", "right", "enter", "ctrl-s"])
```

```output
┌─ Lettera ────────────────────┐
│  File  Opzioni               │
│ ┌───────────────┐            │
│ │ Salva  Ctrl-S │            │
│ │───────────────│            │
│ │ Esci      F10 │            │
│ └───────────────┘            │
└──────────────────────────────┘
salvo: ci, firma: false
```

| tasto | cosa fa |
|---|---|
| `f9` (l'attributo `key` di `MenuBar`), un click su un titolo | apre il menu |
| frecce | cambiano voce e menu |
| `enter`, spazio, un click | scelgono la voce |
| una lettera | va alla prossima voce che comincia così |
| `esc`, `f9`, un click fuori | chiudono senza scegliere |

- L'evento parte **dopo** che il menu si è chiuso: l'osservatore può aprire altre finestre.
- Il tasto di una voce la sceglie anche a menu chiuso, ma arriva per ultimo: se il controllo che ha il fuoco usa quel tasto, la voce non parte. Mentre è
  aperta una finestra di dialogo i tasti di quella sotto non valgono.
- `voce.enabled := false` la spegne: si vede fra parentesi e non si può scegliere. `checked` è `true`, `false`, o `nil` per una voce senza spunta; la
  cambia il programma. `voce.Press()` fa come se l'utente l'avesse scelta.
- Un controllo tuo può avere tasti rapidi suoi ridefinendo `Shortcut(key)`: riceve i tasti che nessuno ha usato.

## 8. Chiudere una finestra, e rifiutarsi

`Close()` chiude la finestra, e così fa `esc`. Prima emette `closing(cancel)`: un osservatore che mette `cancel := true` la tiene aperta, e quelli dopo di lui non
partono. `Close` dà `true` se la finestra si è chiusa davvero.

```cpl2
import tui

class Editor(tui.Window)
  var tui.Field! testo := tui.Field(16)
  var bool! salvato := true
  proc Init()
    title := "Editor"
    Add(testo)
  end
  proc cambia(str! text) observer testo.changed
    salvato := false
  end
end

class Guardia
  var Editor finestra
  proc controlla(bool!@ cancel) observer finestra.closing
    cancel := not finestra.salvato and not tui.Confirm("Esco senza salvare?")
  end
end

var Editor! e := Editor()
var Guardia! g := Guardia()
g.finestra := e
tui.Play(e, ["a", "esc", "tab", "enter"])      -- No
? e.closed
tui.Play(e, ["esc", "enter"])                  -- Yes
? e.closed
```

```output
false
true
```

Una finestra chiusa si può mostrare di nuovo: ritrova i valori che aveva.

## 9. Il tempo che passa

Con `interval` maggiore di 0 la finestra emette `tick()` ogni tanti millisecondi, anche se nessuno preme tasti. Lo fanno anche le finestre
sotto a un'altra. Se un osservatore di `tick` è lento, o apre un'altra finestra, il prossimo `tick` aspetta che abbia finito.

```cpl2
import tui

class Conto(tui.Window)
  var tui.Label! quanto := tui.Label("0 secondi")
  var int! n := 0
  proc Init()
    title := "Conto"
    interval := 1000
    Add(quanto)
  end
end
class Motore
  var Conto conto
  proc avanza() observer conto.tick
    conto.n := conto.n + 1
    conto.quanto.text := Str(conto.n) + " secondi"
  end
end

var Conto! c := Conto()
var Motore! m := Motore()
m.conto := c
for each str! r in tui.Play(c, ["tick", "tick", "tick"], 24, 3)
  ? r
end
```

```output
     ┌─ Conto ───┐      
     │ 3 secondi │      
     └───────────┘      
```

Vale anche ogni `time.Timer` del programma (`docs/moduli in cpl2.md` 4.11): scatta mentre la finestra è aperta, e dopo lo schermo si ridisegna. `tick` finisce con
la finestra, un `Timer` no: si spegne con `Stop()`. In `Play` i timer non scattano: si provano con `Fire()`.

Un programma completo è `docs/orologio con tui.cpl`: un orologio a cifre grandi con una sveglia, fatto con due `Timer`
(`./cpl2 --jit "docs/orologio con tui"`).

Un lavoro lungo si fa a pezzi: una finestra con `interval := 1` ne fa una parte a ogni `tick`, per esempio per 40 millisecondi, e intanto lo schermo si aggiorna
ed `esc` interrompe. È la classe `Lavoro` di `docs/commander con tui.cpl`, che copia e cancella le cartelle.

## 10. Provare senza terminale: `Play`

`tui.Play(finestra, tasti, width := 80, height := 25)` fa lo stesso lavoro di `Run` senza aprire il terminale: manda i tasti uno per uno e ritorna le righe
dello schermo dopo l'ultimo. Serve per le prove automatiche.

- I tasti hanno i nomi di `term.Key`: `"a"`, `"enter"`, `"ctrl-s"`...
- Un click è `"click 3 10"`, riga e colonna dello schermo contate da 0; lo stesso per `"wheel-up 3 10"`.
- `"tick"` fa passare il tempo: le finestre con `interval` emettono `tick`.
- Le finestre aperte dagli osservatori prendono i tasti che restano. Se i tasti finiscono con una finestra aperta, `Play` ritorna lo stesso,
  e le chiamate in attesa (`Confirm`, `Run`) finiscono come se nessuno avesse risposto.
- `tui.Screen()` dà l'ultimo schermo con gli stili: `lines` e `styles`.

## 11. Un controllo tuo

Si deriva `tui.Control` e si ridefinisce quello che serve:

| metodo | cosa fa |
|---|---|
| `func tui.Block! Draw() pure` | il disegno, `height` righe larghe `width` colonne; quello che esce si taglia |
| `proc Measure()` | aggiorna `minWidth` e `minHeight`; si chiama prima di ogni disegno |
| `func bool! CanFocus() pure` | `true` se può avere il fuoco |
| `func bool! Key(str! key)` | un tasto; `true` se l'ha usato |
| `func bool! Mouse(str! key, int! row, int! col)` | `click`, `wheel-up`...; riga e colonna dal suo angolo |
| `func tuple[int, int] Cursor() pure` | dove sta il cursore, `nil` se non si vede |

Un `Block` ha le righe (`lines`) e gli stili (`styles`, una lettera per carattere, come in `term.Draw`). `tui.Blank(larghezza, altezza)` ne dà uno vuoto,
`tui.Paste(dest, src, riga, colonna)` ne scrive uno sopra un altro. `Draw` è `pure`: legge gli attributi e non ne cambia.

```cpl2
import tui
import term

class Stelle(tui.Control)
  var int! n
  event voted(int! n)
  proc Init(int! n := 3)
    this.n := n
    minWidth := 5
  end
  func bool! CanFocus() pure
    result := true
  end
  func tui.Block! Draw() pure
    result := tui.Blank(5, 1)
    result.lines[0] := term.Fit("", n, "★") + term.Fit("", 5 - n, "☆")
  end
  func bool! Key(str! key)
    result := key >= "1" and key <= "5"
    if result
      n := IntVal(key, 0)
      voted(n)
    end
  end
end

class Voto(tui.Window)
  var Stelle! s := Stelle()
  proc Init()
    Add(tui.Columns([tui.Label("Ti piace?"), s]))
  end
  proc grazie(int! n) observer s.voted
    ? "voto ", n
  end
end

for each str! r in tui.Play(Voto(), ["4"], 30, 3)
  ? r
end
```

```output
voto 4
     ┌─────────────────┐      
     │ Ti piace? ★★★★☆ │      
     └─────────────────┘      
```

I nomi che cominciano con `tui_` nelle classi della libreria sono interni.

## 12. I colori

La libreria usa sei stili, e `tui.Theme(parte, fore, back, bold, underline, reverse)` li cambia. Le parti sono `title`, `button`, `focus`, `field`,
`selected` e `menu`; i colori sono quelli di `term.Style`.

```
tui.Theme("title", "yellow", bold := true)
tui.Theme("focus", "black", "cyan")
```

Nei controlli tuoi gli stili sono quelli definiti con `term.Style`: usa lettere **minuscole**, perché le maiuscole sono della libreria.

## 13. Tutti i nomi

- Classi: `Window`, `Rows`, `Columns`, `Frame`, `Label`, `Button`, `CheckBox`, `Field`, `TextArea`, `Canvas` (con `Shape` e `Link`), `List`, `MenuBar`, `Menu`, `MenuItem`; per scriverne altre `Control`, `Panel` (la base di chi contiene controlli), `Block`.
- `Window`: `title`, `grow`, `interval`, `closed`; `Add(controllo)`, `FocusOn(controllo)`, `Close()`; eventi `closing(cancel)`, `tick()`.
- Ogni controllo: `top`, `left`, `width`, `height` (li decide chi lo contiene), `minWidth`, `minHeight`, `grow`, `fill`, `focused` (da leggere).
- `MenuBar`: `menus`, `key`, `Open(i)`. `Menu`: `title`, `items`. `MenuItem`: `text`, `key`, `enabled`, `checked`, `Press()`, evento `chosen()`.
- Funzioni: `Run`, `Play`, `Screen`, `Message`, `Confirm`, `Input`, `Choose`, `Theme`, `Clipboard`, `SetClipboard`, `Blank`, `Paste`, `Wrap(testo, larghezza)` (le righe di un testo, a capo fra le parole), `Center(testo, larghezza)`. Costante: `HOLE`.

| errore | messaggio |
|---|---|
| `Play` da dentro un osservatore | `tui.Play: a window is already open` |
| una parte che non c'è in `Theme` | `tui.Theme: unknown part: bordo` |
| un `Block` senza righe dato a `Paste` (con `-c`) | `pre: src is not a complete Block` |

`tui.cpl` si compila con `make`, e `import tui` funziona da qualunque cartella (`docs/moduli in cpl2.md` 7.1). `cpl2-verify` sulla libreria non trova errori;
quelli che lascia `not proved` sono quasi tutti su valori letti da array o da oggetti di cui non conosce la classe esatta.

## 14. Cosa non c'è ancora

- Sottomenu, tabelle, schede, una barra di avanzamento.
- In `TextArea`: andare a capo da sola quando la riga è più larga, i numeri di riga, i colori secondo la sintassi, cercare all'indietro.
- In `Canvas`: linee che girano intorno alle forme, o con i vertici scelti dall'utente; copiare e incollare forme; portare una forma davanti o dietro (si cambia l'ordine di `shapes`); scorrere da sola quando si trascina oltre il bordo.
- Finestre da spostare o ridimensionare, e barre di scorrimento. Una finestra più grande dello schermo si taglia.
- Selezionare testo in un `Field`, e gli appunti del sistema. Un testo incollato arriva come tanti tasti: in una `TextArea` senza `tabText` una tabulazione sposta il fuoco.
- Togliere un controllo con un metodo: si può cambiare `controls`, ma `current` deve restare un suo indice o `-1`.
- Lavori lunghi in sottofondo: mentre un osservatore gira lo schermo sta fermo (si fanno a pezzi, capitolo 9).
