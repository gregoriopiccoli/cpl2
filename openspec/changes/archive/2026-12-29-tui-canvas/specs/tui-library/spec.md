## ADDED Requirements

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
