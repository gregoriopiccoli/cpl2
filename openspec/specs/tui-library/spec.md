# tui-library Specification

## Purpose
Finestre e controlli a caratteri scritti in cpl2 sopra il modulo `term`: campi, pulsanti, elenchi, disposizione, finestre sovrapposte, eventi, e la prova di un programma senza terminale.

## Requirements

### Requirement: La libreria e' in lib

`make` SHALL compilare `lib/tui.cpl`, e `import tui` SHALL funzionare da un programma in qualunque cartella, senza opzioni.

#### Scenario: programma in un'altra cartella
- **WHEN** dopo `make` si esegue da un'altra cartella un programma con `import tui` e `? tui`
- **THEN** stampa `<module tui>`

### Requirement: Mostrare una finestra

`tui.Run(w)` SHALL aprire il terminale, mostrare `w` e ritornare `true` quando si chiude, rimettendo il terminale com'era anche dopo un errore. Se il terminale non si apre SHALL ritornare `false` senza mostrare niente.

#### Scenario: chiusura con esc
- **WHEN** con una finestra aperta da `tui.Run(w)` si preme `esc`
- **THEN** `Run` ritorna `true` e lo schermo di prima e' di nuovo visibile

#### Scenario: errore in un osservatore
- **WHEN** un osservatore di `ok.pressed` esegue `raise("no")` e si preme il pulsante
- **THEN** il terminale torna com'era e l'errore arriva a chi ha chiamato `Run`

### Requirement: Finestre sopra finestre

`tui.Run` chiamata mentre un'altra finestra e' aperta SHALL mostrare la nuova sopra e ritornare quando questa si chiude. Tasti e click SHALL arrivare solo alla finestra in cima. Un carattere largo coperto a meta' SHALL lasciare uno spazio, e le righe SHALL restare allineate.

#### Scenario: una conferma
- **WHEN** un osservatore esegue `if tui.Confirm("Cancello?")` e l'utente sceglie il pulsante del si'
- **THEN** `Confirm` da' `true`, e la finestra di prima riceve di nuovo i tasti

### Requirement: Il percorso di un tasto

Un tasto SHALL arrivare al controllo che ha il fuoco; se `Key` risponde `false` SHALL passare a chi lo contiene, fino alla finestra. La finestra SHALL usare `tab` e `shift-tab` per spostare il fuoco fra i controlli che possono averlo, ed `esc` per chiudersi.

#### Scenario: tab
- **WHEN** una finestra contiene un'etichetta, un campo e un pulsante, e si preme `tab` con il fuoco sul campo
- **THEN** il fuoco passa al pulsante, e un altro `tab` lo riporta al campo

#### Scenario: nessun controllo
- **WHEN** si preme `tab` in una finestra senza controlli
- **THEN** non succede niente

### Requirement: I click

Un click SHALL arrivare al controllo che sta in quel punto, con riga e colonna contate dal suo angolo, e SHALL dargli il fuoco se puo' averlo. Un click su un `Button` SHALL emettere `pressed` come `enter`.

#### Scenario: click su un pulsante
- **WHEN** il fuoco e' su un campo e si fa click su un pulsante
- **THEN** il pulsante prende il fuoco ed emette `pressed` una volta

### Requirement: Gli eventi dei controlli

I controlli SHALL annunciare con un evento quello che fa l'utente: `Button.pressed()`, `Field.changed(text)`, `CheckBox.changed(checked)`, `List.moved(row)` e `List.chosen(row)`. Quando l'evento parte, gli attributi del controllo SHALL essere gia' aggiornati.

#### Scenario: un campo
- **WHEN** in un campo che contiene `ca` si scrive `s`
- **THEN** l'evento `changed` passa `cas`, e `text` e' gia' `cas`

### Requirement: Rifiutare la chiusura

Prima di chiudersi una finestra SHALL emettere `closing(cancel)`. Se un osservatore mette `cancel` a `true` la finestra SHALL restare aperta e gli altri osservatori SHALL NOT girare.

#### Scenario: modifiche non salvate
- **WHEN** un osservatore di `closing` mette `cancel := true` e si preme `esc`
- **THEN** la finestra resta aperta

### Requirement: La disposizione

`Rows` SHALL mettere i controlli uno sotto l'altro e `Columns` uno accanto all'altro. Ognuno SHALL avere almeno la sua misura minima, finche' c'e' posto; lo spazio che avanza SHALL andare a quelli con `grow`. Quando il terminale cambia dimensione la disposizione SHALL essere rifatta.

#### Scenario: un campo che cresce
- **WHEN** `Columns` contiene un'etichetta larga 6 e un campo con minimo 10 e `grow`, in 40 colonne
- **THEN** l'etichetta resta larga 6 e il campo occupa il resto

### Requirement: Il disegno di un controllo

`Draw()` SHALL essere `pure` e dare un `Block` con `height` righe larghe `width` colonne. Una classe del programma che deriva da `Control` e ridefinisce `Draw` e `Key` SHALL stare in una finestra come i controlli della libreria.

#### Scenario: un controllo del programma
- **WHEN** una classe `Stelle(tui.Control)` ridefinisce `Draw` ed e' aggiunta a una finestra
- **THEN** la finestra mostra il suo disegno al suo posto

### Requirement: Il tempo che passa

Una finestra con `interval` maggiore di 0 SHALL emettere `tick()` circa ogni `interval` millisecondi, anche se nessuno preme tasti.

#### Scenario: un orologio
- **WHEN** una finestra con `interval := 1000` resta aperta tre secondi senza tasti
- **THEN** `tick` e' stato emesso due o tre volte e lo schermo si e' aggiornato

### Requirement: Provare senza terminale

`tui.Play(w, keys, width, height)` SHALL mandare a `w` i tasti dati e ritornare le righe dello schermo dopo l'ultimo, senza aprire il terminale. Le finestre aperte dagli osservatori SHALL prendere i tasti che restano.

#### Scenario: scrivere un nome
- **WHEN** si esegue `tui.Play(Saluto(), ["A", "d", "a"], 40, 8)`
- **THEN** il risultato ha 8 righe larghe 40 colonne e una contiene `Ada`

### Requirement: I timer durante tui.Run

Durante `tui.Run` i timer del programma SHALL scattare, e dopo ogni scatto lo schermo SHALL essere ridisegnato. I controlli SHALL NOT ricevere un tasto per questo.

#### Scenario: un osservatore cambia un'etichetta
- **WHEN** l'osservatore di un `time.Timer(1000)` assegna `ora.text` mentre la finestra e' aperta
- **THEN** la finestra mostra il testo nuovo senza che si prema un tasto

### Requirement: Il menu

`tui.MenuBar` SHALL mostrare i titoli dei suoi menu su una riga. `f9`, o un click su un titolo, SHALL aprire il menu sotto il titolo; le frecce SHALL cambiare voce e menu, `esc` o un click fuori SHALL chiuderlo senza scegliere. Le righe di separazione e le voci spente SHALL NOT potersi scegliere.

#### Scenario: scegliere una voce
- **WHEN** si preme `f9`, poi `down`, poi `enter`
- **THEN** il menu si chiude e parte `chosen` della seconda voce del primo menu, una volta

#### Scenario: esc
- **WHEN** si preme `f9` e poi `esc`
- **THEN** il menu si chiude, la finestra resta aperta e nessun `chosen` parte

### Requirement: I tasti rapidi

Un tasto che il controllo con il fuoco e chi lo contiene non usano SHALL scegliere la voce accesa che ha quel tasto in `key`, senza aprire il menu.

#### Scenario: tasto usato dal campo
- **WHEN** una voce ha `key` `x`, il fuoco e' su un campo e si preme `x`
- **THEN** il campo riceve la lettera e la voce non parte

### Requirement: Cornice

`tui.Frame(title, controls)` SHALL disporre i controlli come `Rows` dentro una cornice con il titolo.

#### Scenario: una cornice in una finestra
- **WHEN** una finestra contiene `tui.Frame("Dati", [campo])`
- **THEN** il campo ha attorno una cornice con scritto `Dati`

### Requirement: Domande

`tui.Input` SHALL dare il testo scritto, o `nil` con `esc`. `tui.Choose` SHALL dare il numero del pulsante scelto, contato da 0, o `-1` con `esc`.

#### Scenario: un nome
- **WHEN** si chiama `tui.Input("Nome")`, si scrive `ab` e si preme `enter`
- **THEN** il risultato e' `ab`

### Requirement: Lo stile delle righe

`List.styles` SHALL dare lo stile della riga con lo stesso numero, una lettera di `term.Style`; la riga scelta SHALL restare riconoscibile.

#### Scenario: righe segnate
- **WHEN** `styles` e' `["", "m"]`
- **THEN** la seconda riga, se non e' quella scelta, e' disegnata con lo stile `m`

### Requirement: Un testo su piu' righe

`tui.TextArea` SHALL mostrare e modificare un testo di piu' righe, scorrendo perche' il cursore si veda dopo ogni tasto. `text` SHALL dare tutto il testo, con le righe separate da `Chr(10)`; assegnarlo SHALL mettere il cursore all'inizio senza emettere eventi.

#### Scenario: una riga nuova
- **WHEN** in una `TextArea` che contiene `ab`, con il cursore dopo `a`, si preme `enter`
- **THEN** `lines` ha due righe, `a` e `b`, il cursore e' all'inizio della seconda e parte `changed()`

### Requirement: Selezione e appunti

I tasti di movimento con `shift`, e il mouse trascinato, SHALL selezionare. Scrivere SHALL sostituire la selezione. `ctrl-c`, `ctrl-x` e `ctrl-v` SHALL usare gli appunti del programma, gli stessi di `tui.Clipboard()`.

#### Scenario: tagliare e incollare
- **WHEN** si preme `shift-end` all'inizio di una riga `uno`, poi `ctrl-x`, poi due volte `ctrl-v`
- **THEN** la riga e' `unouno`

### Requirement: Annullare e ripetere

`Undo()` SHALL togliere l'ultima modifica e rimettere il cursore dov'era; `Redo()` SHALL rifarla, finche' non se ne fa un'altra. `modified` SHALL essere `false` quando il testo e' quello assegnato o quello che c'era a `modified := false`, anche se ci si e' tornati annullando.

#### Scenario: annullare tutto
- **WHEN** si scrive `ab` in un testo appena assegnato e si preme `ctrl-u`
- **THEN** il testo e' quello di prima e `modified` e' `false`

### Requirement: Cercare e sostituire

`Find` SHALL selezionare la prossima occorrenza dopo il cursore, ricominciando dall'inizio, e dare `false` se non c'e'. `ReplaceAll` SHALL sostituirle tutte, dire quante sono e annullarsi in una volta.

#### Scenario: dalla fine all'inizio
- **WHEN** il cursore e' dopo l'unica occorrenza di `casa` e si chiama `Find("CASA")`
- **THEN** il risultato e' `true` e `Selected()` e' `casa`

### Requirement: Il tasto tab in un testo

In una `TextArea` `tab` SHALL passare al controllo dopo se `tabText` e' `""`, altrimenti SHALL scrivere `tabText`. `shift-tab` SHALL passare sempre al controllo prima.

#### Scenario: spazi
- **WHEN** `tabText` e' due spazi e si preme `tab`
- **THEN** il testo ha due spazi in piu' e il fuoco non si sposta

### Requirement: Molti tasti insieme

Quando durante `tui.Run` sono gia' arrivati altri tasti lo schermo SHALL poter essere ridisegnato dopo l'ultimo. Ogni tasto SHALL arrivare comunque, in ordine, con i controlli gia' misurati e disposti.

#### Scenario: un testo incollato
- **WHEN** si incollano 80 righe in una `TextArea`
- **THEN** il testo le contiene tutte nell'ordine, e lo schermo finale mostra le ultime

### Requirement: Un'area di lavoro con forme

`tui.Canvas` SHALL mostrare le forme di `shapes`, ognuna con il disegno che da' il suo `Draw`, e scorrere nei due versi. Una forma SHALL potersi derivare da `tui.Shape` ridefinendo `Measure` e `Draw`; un `tui.HOLE` nel disegno SHALL lasciar vedere quello che c'e' sotto.

#### Scenario: due forme
- **WHEN** un `Canvas` contiene una forma in riga 0 e una in riga 7
- **THEN** si vedono tutte e due, ognuna al suo posto

### Requirement: Scegliere e spostare con il mouse

Un click su una forma SHALL sceglierla, e trascinarla SHALL spostare tutte quelle scelte, senza uscire in alto o a sinistra. Con `ctrl-` o `shift-` il click SHALL aggiungerla o toglierla dalla scelta; trascinare dal vuoto SHALL scegliere le forme dentro il riquadro.

#### Scenario: spostare
- **WHEN** si preme su una forma, si trascina di due righe e si rilascia
- **THEN** la forma e' due righe sotto e parte `changed()`

### Requirement: Aprire una forma scelta

Un click su una forma gia' scelta, senza trascinare, SHALL emettere `opened(shape)` al rilascio; cosi' `enter`. Il primo click SHALL solo sceglierla.

#### Scenario: due click
- **WHEN** si fa click due volte sulla stessa forma
- **THEN** `opened` parte una volta, dopo il secondo

### Requirement: Aggiungere e cancellare forme

`Insert` SHALL aggiungere una forma nel punto dell'ultimo click e sceglierla. `Delete` e il tasto `delete` SHALL togliere le forme scelte e le linee che arrivano a loro.

#### Scenario: cancellare una forma collegata
- **WHEN** si cancella una forma con due linee
- **THEN** spariscono la forma e le due linee, e un `Undo` rimette tutto

### Requirement: Annullare in un Canvas

`Undo` e `Redo` SHALL togliere e rifare una modifica intera: un trascinamento, uno spostamento con le frecce di seguito, una cancellazione, o quello che il programma cambia dopo `Checkpoint()`. `modified` SHALL tornare `false` annullando fino al punto salvato.

#### Scenario: frecce di seguito
- **WHEN** si sposta una forma con tre frecce e si preme `ctrl-u`
- **THEN** la forma torna dov'era prima della prima

### Requirement: Linee fra le forme

Un `tui.Link` SHALL disegnare una linea dal bordo di `source` a quello di `target`, con la scritta, la punta e il tratteggio chiesti, e seguirle quando si spostano. `Connect()` SHALL far scegliere due forme, con due click o trascinando, e poi emettere `connected(source, target)`; `esc` o un click nel vuoto SHALL rinunciare.

#### Scenario: una forma collegata si sposta
- **WHEN** si trascina una forma che ha una linea
- **THEN** la linea arriva al suo bordo nel posto nuovo

### Requirement: Forme che ne contengono altre

Una forma `container` SHALL stare dietro alle altre, prendersi solo dal bordo, e spostandosi portare con se' le forme che stanno tutte dentro. Una forma `resizable` scelta SHALL cambiare misura trascinando l'angolo in basso a destra.

#### Scenario: spostare un contenitore
- **WHEN** si trascina il bordo di un contenitore che ha dentro due forme
- **THEN** si spostano tutte e tre
