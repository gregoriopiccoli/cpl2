## ADDED Requirements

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
