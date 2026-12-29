## ADDED Requirements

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
