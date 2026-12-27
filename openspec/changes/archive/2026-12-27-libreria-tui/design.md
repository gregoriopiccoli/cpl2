# Design

## Context
Un prototipo del 2026-12-27 (220 righe di libreria, un programma in un altro modulo, tasti finti) ha risposto ai dubbi:

- una classe del programma deriva da `tui.Window` e osserva un `tui.Button` senza niente di nuovo nel linguaggio;
- una finestra aperta da un osservatore si sovrappone bene, anche tagliando a meta' un ideogramma;
- il disegno puo' essere `pure`: basta che la classe del disegno non abbia `Init` ne' inizializzatori, perche' costruirla in una funzione pura non e' ammesso altrimenti;
- velocita': 0,07 ms per disegnare una finestra piccola e gestire un tasto, 0,27 ms per sovrapporre 100x40 celle a uno schermo di 200x50. Tradurre in C++ non serve;
- `verify` sul prototipo: 130 dimostrati, 4 confutati, 56 non dimostrati. Uno dei confutati e' un errore vero: `tab` in una finestra senza controlli divide per zero.

## Decisioni
D2, D6 e l'elenco dei controlli confermati dal proprietario il 2026-12-27. La libreria e' scritta tutta in cpl2.

### D1. Un file solo
`lib/tui.cpl`. `verify` dimostra di piu' dentro un modulo che fra moduli (stati, invarianti e attributi delle classi di un altro modulo non li conosce), e chi legge trova tutto insieme. Si dividera' quando crescera': i nomi resteranno `tui.X` con una facciata.

### D2. I nomi in inglese
Classi, metodi e proc con la maiuscola (`Button`, `Draw`, `Run`), attributi ed eventi in minuscolo (`text`, `pressed`), come nei moduli nativi (`term.Key`, `file.File`). Un nome e' parte dell'interfaccia, e i messaggi sono gia' in inglese. I commenti del sorgente restano in italiano.

### D3. I tasti scendono, gli avvisi salgono
Un tasto va con un metodo al controllo che ha il fuoco: `Key(k)` risponde `true` se l'ha usato. Se risponde `false` ci prova chi lo contiene, fino alla finestra, che usa `tab`, `shift-tab` ed `esc`. Quello che succede si annuncia con gli eventi: `Button.pressed()`, `Field.changed(text)`, `CheckBox.changed(checked)`, `List.moved(row)`, `List.chosen(row)`.

Cosi' chi "blocca" un tasto lo decide la struttura della finestra, non l'ordine in cui gli osservatori si sono collegati.

### D4. Il disegno e' puro e intero
`Draw()` di un controllo e' `pure` e da' un `Block`: righe e stili, sempre larghe `width` e alte `height`. A ogni giro si ridisegna tutto, e `term.Draw` scrive solo le differenze. Nessun controllo deve dire "sono cambiato", che e' l'errore piu' comune in questo tipo di librerie.

### D5. Posizione e dimensione
Ogni controllo ha `width` e `height`, che decide chi lo contiene, e una misura minima propria. `Rows` mette i controlli uno sotto l'altro, `Columns` uno accanto all'altro: ognuno riceve il suo minimo, e lo spazio che avanza va a quelli con `grow := true`. Nell'altro verso vale il minimo, o tutto lo spazio con `fill := true`. Si ricalcola prima di ogni disegno, quindi un cambio di dimensione del terminale non richiede niente. Quello che non ci sta si taglia.

Un click va al controllo in quel punto, che riceve riga e colonna contate da se' e prende il fuoco se puo'. Con piu' finestre lo riceve solo quella in cima.

Niente posizioni scritte a mano: con finestre che cambiano dimensione sono quasi sempre sbagliate. Chi ne ha bisogno deriva da `Control`.

### D6. Le finestre di dialogo sono chiamate
`tui.Run(w)` ritorna quando `w` si chiude. Dentro un osservatore apre una finestra sopra le altre e aspetta: il codice si legge in ordine, `if tui.Confirm("Cancello?")`, senza spezzarlo in due osservatori. Intanto solo quella in cima riceve tasti e click; le altre si vedono sotto.

Il terminale si apre con la prima `Run` e si chiude quando finisce, anche per un errore (`try`/`finally`). `Run` da' `false` se il terminale non si apre, con il motivo in `term.Error()`.

`Window.closing(bool!@ cancel) until cancel` permette di rifiutare la chiusura.

### D7. Il tempo
Una finestra con `interval` maggiore di zero emette `tick()` ogni tanti millisecondi. Basta per un orologio o per guardare ogni tanto un socket. Un osservatore lungo ferma l'interfaccia: cpl2 non ha thread.

### D8. Gli stili
La libreria usa le lettere maiuscole come nomi di stile, le minuscole restano al programma. `tui.Theme(...)` ridefinisce i suoi colori. Il fuoco si vede anche senza colori (`NO_COLOR`), perche' usa testo e sfondo scambiati.

### D9. Provare senza terminale
`tui.Play(w, tasti, width := 80, height := 25)` manda i tasti uno per uno e da' le righe dello schermo dopo l'ultimo, senza toccare `term.Open`. Un click e' `"click 3 10"`. Le finestre aperte dagli osservatori prendono i tasti che restano. Se i tasti finiscono con una finestra aperta, `Play` la lascia e ritorna. Le prove della libreria e quelle di chi la usa sono cosi' normali fixture di `runtest`.

### D10. `verify` sulla libreria
Obiettivo: nessun `refuted`, i `not proved` letti uno per uno e il loro elenco tenuto come atteso, cosi' un peggioramento si vede. L'invariante su `current` serve anche a questo. `pos` di `Field` e `row` di `List` invece non hanno invarianti: il programma assegna `text` e `items` quando vuole, e la libreria li riporta dentro i limiti quando li usa.

### D11. `make` e `lib/`
I `.pcd` di `lib/` si costruiscono con `make` e non vanno in git, come gli eseguibili. Senza, un `import tui` fallirebbe (la ricerca si ferma al `.cpl`).

## Non fatto in questa change
Menu, tabelle, testo su piu' righe, schede, barre di avanzamento, trascinamento delle finestre, selezione e appunti, doppio click.

## Rischi
- Emoji e caratteri combinati: il terminale puo' contarli diversamente da `term`. Vale gia' per `term`, dove la prova a mano e' aperta.
- La libreria fissa abitudini: i nomi e la forma degli eventi e' meglio discuterli ora, prima che ci siano programmi.
