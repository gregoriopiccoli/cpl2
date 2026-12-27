# Il terminale a schermo intero in cpl2: il modulo `term`

Con `import term` un programma cpl2 prende tutto lo schermo del terminale, legge i tasti e il mouse uno alla volta, e disegna righe di testo con
colori. È la base per fare menu, liste ed editor a caratteri. Il modulo non ha finestre né controlli: solo tasti, righe e stili.

La descrizione breve di ogni funzione è in `nativi/term.cpl`.

Ogni blocco `cpl2` è un programma intero. Quelli seguiti da un blocco `output` stampano quello con `./cpl2 -c`; gli altri usano lo schermo e si
provano in un terminale.

## Indice

1. Il giro di un programma
2. I tasti
3. Disegnare
4. Gli stili
5. Misurare un testo
6. Il cursore
7. Il mouse
8. Quando la finestra cambia
9. Le stampe con `?`
10. Come si chiude
11. `verify` ed `elaborate`
12. Tutte le operazioni
13. Cosa non c'è ancora

---

## 1. Il giro di un programma

```cpl2
import term

if not term.Open()
  ? term.Error()
else
  var str! k := ""
  while k <> "esc"
    term.Draw(["Premi un tasto, esc per uscire", "ultimo: " + k])
    k := term.Key()
  end
  term.Close()
end
```

Il programma apre il terminale, e poi ripete: disegna **tutto** lo schermo, aspetta un tasto, cambia i suoi dati. Non deve ricordarsi che cosa c'era
prima sullo schermo: `Draw` confronta e scrive solo quello che è cambiato, quindi ridisegnare tutto costa poco (meno di mezzo millisecondo per
uno schermo di 200 colonne per 50 righe).

`Open` dà `false` quando non c'è un terminale adatto, per esempio in un programma lanciato da un servizio. Usa il terminale del processo e non lo
standard input: funziona anche con `cat dati.txt | ./cpl2 prog`.

`term` non è una parola riservata: chi non importa il modulo può chiamare così una variabile.

## 2. I tasti

`term.Key()` aspetta un tasto e lo dà come testo:

| tasto | testo |
|---|---|
| un carattere | se stesso: `a`, `A`, `è`, `日`; la barra spaziatrice è `" "` |
| tasti speciali | `enter`, `tab`, `esc`, `backspace`, `delete`, `insert`, `up`, `down`, `left`, `right`, `home`, `end`, `pageup`, `pagedown` |
| tasti funzione | `f1` ... `f12` |
| con modificatori | davanti, in quest'ordine: `ctrl-`, `alt-`, `shift-`. `ctrl-s`, `alt-x`, `shift-tab`, `ctrl-shift-up` |
| la finestra è cambiata | `resize` (sezione 8) |
| è scattato un `time.Timer` | `timer`: è il momento di ridisegnare (`docs/moduli in cpl2.md` 4.11). Solo se il programma ne ha accesi |

Un carattere ha `k.Len = 1`, tutti gli altri nomi sono più lunghi.

- `term.Key(500)` aspetta al massimo 500 millisecondi, poi dà `nil`: serve a un orologio o a un lavoro che va avanti. `term.Key(0)` non aspetta.
- Il terminale non distingue tutto: Ctrl-I è `tab`, Ctrl-M è `enter`, e molti terminali non mandano Ctrl con le cifre o Shift con enter.
- `esc` arriva con 50 millisecondi di ritardo, il tempo per capire che non è l'inizio di un altro tasto.
- Ctrl-C termina il programma. Con `term.Open(ctrl_c := true)` arriva invece da `Key` come `ctrl-c`: allora l'uscita la deve offrire il programma.

## 3. Disegnare

`term.Draw(lines)` mostra le righe dell'array dall'alto. Quello che non ci sta si taglia, le righe che mancano sono vuote. `term.Width()` e
`term.Height()` danno le dimensioni, anche con il terminale chiuso (`nil` se non c'è).

Una lista che si scorre:

```cpl2
import term

func array[str] schermo(array[str]! voci, int! scelta, int! righe, int! colonne) pure
  var int! prima := massimo(0, scelta - righe + 1)
  result := [term.Fit(iif(i = scelta, "> ", "  ") + voci[i], colonne) for each int i in intervallo(prima, voci.Len, righe)]
end
func int! massimo(int! a, int! b) pure
  result := iif(a > b, a, b)
end
func array[int] intervallo(int! da, int! fino, int! quanti) pure
  var array[int] r := []
  for int i := da to iif(da + quanti < fino, da + quanti, fino) - 1
    r.Append(i)
  end
  result := r
end

var array[str]! voci := []
for int i := 1 to 100
  voci.Append("voce " + Str(i))
end
var int! scelta := 0
var str! k := ""
if term.Open()
  while k <> "esc" and k <> "enter"
    term.Draw(schermo(voci, scelta, term.Height(), term.Width()))
    k := term.Key()
    switch k
      case "down"
        scelta := iif(scelta < voci.Len - 1, scelta + 1, scelta)
      case "up"
        scelta := iif(scelta > 0, scelta - 1, 0)
    end
  end
  term.Close()
  if k = "enter"
    ? voci[scelta]
  end
end
```

La funzione che compone lo schermo è `pure`: prende i dati e dà le righe. Si prova con `test` e con `assert` senza nessun terminale.

I caratteri di controllo dentro una riga compaiono come `?`: un testo che viene da fuori non può comandare il terminale.

## 4. Gli stili

Uno stile ha per nome **un carattere**. `Draw` prende un secondo array, con una riga di nomi per ogni riga di testo: il carattere numero `i` è lo stile
del carattere numero `i`. Lo spazio, e quello che manca, sono lo stile normale.

```cpl2
import term

term.Style("t", fore := "yellow", bold := true)
term.Style("e", fore := "bright-white", back := "red")
if term.Open()
  term.Draw(["Archivio clienti", "", "ERRORE: disco pieno"],
            ["tttttttttttttttt", "", "eeeeeee"])
  term.Key()
  term.Close()
end
```

- I colori sono `black`, `red`, `green`, `yellow`, `blue`, `magenta`, `cyan`, `white`, anche con `bright-` davanti. Senza `fore` o `back` resta il colore
  del terminale.
- Gli altri attributi sono `bold`, `underline` e `reverse` (testo e sfondo scambiati).
- Gli stili si definiscono quando si vuole, anche prima di `Open`; ridefinirne uno vale dal `Draw` seguente, che ricolora quello che lo usa.
- Uno stile mai definito è un errore: `Draw: unknown style: z`.
- Chi mette la variabile d'ambiente `NO_COLOR` non vuole colori: `term` li ignora e tiene il resto. Non affidare un'informazione al solo colore.

## 5. Misurare un testo

Un carattere non occupa sempre una colonna: ideogrammi ed emoji ne prendono due, un accento che si combina nessuna. Per incolonnare si usano
`TextWidth` e `Fit`, non `Len`. Sono `pure` e non chiedono un terminale.

```cpl2
import term

? term.TextWidth("caffè"), " ", term.TextWidth("日本"), " ", "日本".Len
for each str! nome in ["Anna", "日本", "Massimiliano"]
  ? "|", term.Fit(nome, 8), "|", term.Fit(nome, 8, "."), "|"
end
```

```output
5 4 2
|Anna    |Anna....|
|日本    |日本....|
|Massimil|Massimil|
```

Il testo di `Fit` è lungo **esattamente** le colonne chieste. Le larghezze vengono dalle tabelle Unicode; qualche terminale ne usa altre per le emoji più
recenti o composte, e lì una riga può apparire spostata.

## 6. Il cursore

Il cursore è nascosto. `Draw(lines, styles, row, col)` lo mostra in quella riga e colonna, contate da 0.

```cpl2
import term

var str! testo := ""
var str! k := ""
if term.Open()
  while k <> "enter" and k <> "esc"
    term.Draw(["Nome: " + testo], row := 0, col := 6 + term.TextWidth(testo))
    k := term.Key()
    if k = "backspace"
      testo := testo.Left(iif(testo.Len > 0, testo.Len - 1, 0))
    elseif k.Len = 1
      testo := testo + k
    end
  end
  term.Close()
  ? "ciao ", testo
end
```

La colonna è dello schermo: dopo un testo si calcola con `TextWidth`, non con `Len`.

## 7. Il mouse

Si chiede con `term.Open(mouse := true)`. Gli eventi arrivano da `Key` come i tasti: `click`, `right-click`, `middle-click`, `drag`, `release`, `wheel-up`,
`wheel-down`, con gli stessi modificatori davanti (`ctrl-wheel-up`). `term.MouseRow()` e `term.MouseCol()` danno riga e colonna dell'ultimo, da 0.

```cpl2
import term

var str! k := ""
var str! dove := "clicca da qualche parte"
if term.Open(mouse := true)
  while k <> "esc"
    term.Draw([dove])
    k := term.Key()
    if k = "click"
      dove := "riga " + Str(term.MouseRow()) + ", colonna " + Str(term.MouseCol())
    end
  end
  term.Close()
end
```

- Con il mouse acceso, per selezionare il testo dello schermo bisogna di solito tenere premuto Shift: per questo è spento se non lo chiedi.
- Il movimento senza pulsanti premuti non arriva, e il doppio click è due `click`.
- Il terminale può tenere per sé alcune combinazioni, come Shift con un click.

## 8. Quando la finestra cambia

Se la finestra cambia dimensione `Key` dà `resize`. Un programma che a ogni giro ridisegna con `Width()` e `Height()` non deve fare altro. `resize` arriva
anche quando il programma riprende dopo Ctrl-Z.

## 9. Le stampe con `?`

Con il terminale aperto una `?` non rovina il disegno: quello che il programma stampa resta in memoria e compare dopo `Close`, nell'ordine. Lo stesso vale
per i messaggi di errore. Se l'uscita è rediretta (`> diario.txt`) la riga ci va subito: è un modo comodo di seguire un programma mentre gira.

Un programma lanciato con `os.Exec` senza `output` scrive invece direttamente sul terminale, sopra il disegno: raccogli la sua uscita in un `file.Pipe`, o chiudi
prima il terminale.

## 10. Come si chiude

Il terminale torna com'era, con le sue impostazioni e lo schermo di prima:

- con `term.Close()`, che su un terminale chiuso non fa niente;
- alla fine del programma, anche senza `Close`;
- dopo un errore non preso: il messaggio si legge sullo schermo normale;
- dopo Ctrl-C o un segnale che ferma il programma, e se l'interprete cade;
- mentre il programma è fermo per Ctrl-Z.

Solo `kill -9` non si può intercettare: in quel caso il comando `reset` rimette a posto il terminale.

## 11. `verify` ed `elaborate`

Per `verify` le funzioni di `term` non cambiano niente del programma. `Key`, `Width`, `Height`, `MouseRow` e `MouseCol` possono dare `nil`: assegnarli a un `str!` o a un
`int!` è `not proved`, anche se `Key()` senza `timeout` non lo dà mai. Le condizioni sugli argomenti di `Key`, `Fit` e `Style` sono gli obblighi `pre of term.Key`...
Non si controlla che il terminale sia aperto, né che gli stili usati in `Draw` siano definiti.

`elaborate` non esegue un programma che importa `term`, a meno di `--run`.

## 12. Tutte le operazioni

| operazione | risultato |
|---|---|
| `Open(ctrl_c := false, mouse := false)` | `true`, o `false` con il motivo in `Error()` |
| `Close()` | |
| `Opened()` | `bool` |
| `Error()` | perché l'ultima `Open` non è riuscita, `""` se è riuscita |
| `Key(timeout)` | il tasto; `nil` se il tempo scade |
| `MouseRow()`, `MouseCol()` | dell'ultimo evento del mouse, `nil` prima del primo |
| `Width()`, `Height()` | colonne e righe, `nil` senza terminale |
| `Draw(lines, styles, row, col)` | |
| `Style(name, fore, back, bold := false, underline := false, reverse := false)` | |
| `TextWidth(text)` | le colonne di un testo |
| `Fit(text, width, fill := " ")` | un testo di `width` colonne, al più un milione |

| errore | quando |
|---|---|
| `Open: the terminal is already open` | due `Open` senza `Close` |
| `Key: the terminal is not open`, `Draw: the terminal is not open` | prima di `Open` |
| `Key: the terminal is gone` | la finestra è stata chiusa, e il programma ignora il segnale |
| `Key: timeout is negative` | |
| `Draw: unknown style: z` | manca `term.Style("z", ...)` |
| `Style: unknown color: giallo` | |
| `Style: name must be one character, not a space` | |
| `Fit: width is negative`, `Fit: width is too large` | |
| `Fit: fill must be one character, one column wide` | |

## 13. Cosa non c'è ancora

- Finestre, campi, liste e pulsanti: li dà la libreria `tui`, scritta sopra questo modulo (`docs/tui in cpl2.md`).
- Un testo incollato arriva come tanti tasti, uno per carattere.
- I 256 colori e i colori RGB; il titolo della finestra; gli appunti.
- Aspettare insieme un tasto e un'altra cosa, come un `Socket` o un `Pipe`: per ora si alternano attese brevi.
- La prova su Windows: il codice c'è, ma non è mai stato compilato.
